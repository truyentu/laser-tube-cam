import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import assert from 'node:assert/strict';
import {fileURLToPath} from 'node:url';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';
import {verifyProject} from '../docs/skills/inspire/scripts/project.mjs';

const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const work='docs/drafts/tubekit/B01';
const read=p=>fs.readFileSync(path.join(root,p),'utf8');
const json=p=>JSON.parse(read(p));
const hash=p=>crypto.createHash('sha256').update(fs.readFileSync(path.join(root,p))).digest('hex').toUpperCase();
const exists=(base,url)=>{
  if(!url||url.startsWith('#')||/^(?:https?:|data:|mailto:)/i.test(url))return;
  assert(!/^[a-z]+:/i.test(url),'Unexpected URL scheme: '+url);
  const target=path.resolve(root,base,decodeURIComponent(url.split(/[?#]/)[0]));
  assert(!path.relative(root,target).startsWith('..'),'Link escapes project: '+url);
  assert(fs.statSync(target).isFile(),'Missing link: '+url);
};
const walk=dir=>fs.readdirSync(dir,{withFileTypes:true}).flatMap(d=>d.isDirectory()?walk(path.join(dir,d.name)):[path.join(dir,d.name)]);
const reports=[];
for(const scope of ['MAIN','PART']){
  const dir=`${work}/review/${scope}-R01-P2`,manifest=json(`${dir}/REVIEW_SNAPSHOT.json`),data=json(`${dir}/REVIEW_DATA.json`);
  assert.equal(manifest.approval,'NOT_REVIEWED');
  for(const artifact of manifest.artifacts)assert.equal(hash(`${dir}/${artifact.path}`),artifact.sha256.toUpperCase(),`Hash drift: ${dir}/${artifact.path}`);
  const listed=manifest.artifacts.map(a=>a.path).concat('REVIEW_SNAPSHOT.json').sort();
  const actual=walk(path.join(root,dir)).map(p=>path.relative(path.join(root,dir),p).replaceAll('\\','/')).sort();
  assert.deepEqual(actual,listed,'Snapshot inventory differs');
  for(const source of manifest.sources)assert.equal(hash(`docs/${source.path}`),source.sha256.toUpperCase(),'Source hash drift');
  const html=read(`${dir}/REVIEW.html`);
  const embedded=JSON.parse(html.match(/<script id="inspire-data" type="application\/json">([\s\S]*?)<\/script>/)[1]);
  assert.deepEqual(embedded.data,data,'Viewer data differs');
  assert.deepEqual(json(`${dir}/FUNCTIONS.json`).functions,manifest.functions,'Function contracts differ');
  assert.deepEqual(data.functions,manifest.functions,'Review function contracts differ');
  for(const variant of data.variants){
    for(const url of [variant.source?.image,variant.source?.page,variant.draft?.html,variant.draft?.image])exists(dir,url);
    assert.equal(new URL(variant.draft.html,'https://local.invalid/').searchParams.get('state'),variant.state);
  }
  for(const name of ['prototype.html','prototype.css']){
    const content=read(`${dir}/${name}`);
    for(const m of content.matchAll(/(?:href|src)="([^"]+)"/g))exists(dir,m[1]);
    for(const m of content.matchAll(/url\(['"]?([^'"\)]+)['"]?\)/g))exists(dir,m[1]);
  }
  reports.push({scope,baseline:manifest.baseline_id,artifacts:manifest.artifacts.length,variants:data.variants.length,functions:manifest.functions.length,hashes:'PASS',links:'PASS'});
}
for(const m of read('OPEN-REVIEW.html').matchAll(/(?:href|src)="([^"]+)"/g))exists('.',m[1]);
const registry=JSON.parse(read('docs/APPROVALS.md').match(/<!-- APPROVAL_REGISTRY -->\s*```json\s*([\s\S]*?)```/)[1]);
for(const screen of registry.screens.filter(s=>['TK-MAIN-001','TK-PART-001'].includes(s.id))){
  assert(['NOT_REVIEWED','APPROVED'].includes(screen.layout));assert.equal(screen.functions,'NOT_REVIEWED');
  if(screen.layout==='APPROVED')assert(screen.baseline,'Approved layout must select an immutable baseline');
  assert(/-(?:R01-P2|R02-P1)\/REVIEW\.html$/.test(screen.draft));exists('docs',screen.draft);
}
const approvalIntegrity=verifyProject(root);assert.equal(approvalIntegrity.status,'PASS',JSON.stringify(approvalIntegrity));
const out=`debug_output/tubekit-b01-final-qa-${new Date().toISOString().replace(/[-:.]/g,'')}`;
fs.mkdirSync(path.join(root,out),{recursive:true});
const check=(type,selector,extra={})=>({type,selector,...extra});
const mainActions=[
  check('assertText','#source-label',{text:'CONTEXT ONLY'}),
  check('fill','#select-state',{value:'loaded'}),
  check('assertText','#draft-note',{text:'not CAD geometry'}),
  check('fill','#select-state',{value:'selected'}),
  check('assertText','#draft-note',{text:'yellow'}),
  check('click','#function-list [data-function-id="TK-F07"]'),
  check('assertText','#function-detail',{text:'1–9999'}),
  check('click','[data-tab="data"]'),check('assertText','#data-panel',{text:'requested_quantity'}),
  check('click','[data-tab="navigation"]'),check('assertText','#navigation-panel',{text:'TK-PART-001'}),
  check('click','[data-tab="open"]'),check('assertText','#open-panel',{text:'missing locally'}),
  check('click','#show-live'),check('waitFor','#draft-frame'),check('assertHidden','#draft-stage'),
  check('click','#show-image'),check('assertHidden','#live-stage'),
  check('click','[data-tab="functions"]'),check('assertText','#function-detail',{text:'TK-F07'})
];
const partActions=[
  check('assertText','#source-label',{text:'five-profile chooser'}),
  check('click','#hotspots [data-function-id="TK-F02"]'),check('assertText','#function-detail',{text:'Choose standard profile'}),
  check('fill','#select-state',{value:'dimensions'}),check('assertHidden','#source-stage'),
  check('assertText','#source-note',{text:'All fields/defaults/validation here are target proposals'}),
  check('fill','#select-state',{value:'dimension-error'}),check('assertText','#draft-note',{text:'wall 30 at D60'}),
  check('click','#function-list [data-function-id="TK-F04"]'),check('assertText','#function-detail',{text:'Entire fields/rules/creation PROPOSED'}),
  check('click','[data-tab="data"]'),check('assertText','#data-panel',{text:'requested_quantity'}),
  check('click','[data-tab="navigation"]'),check('assertText','#navigation-panel',{text:'loaded'}),
  check('click','[data-tab="open"]'),check('assertText','#open-panel',{text:'outside R01'}),
  check('click','#show-live'),check('waitFor','#draft-frame'),check('assertHidden','#draft-stage'),
  check('click','#show-image'),check('assertHidden','#live-stage'),
  check('click','[data-tab="functions"]'),check('assertText','#function-detail',{text:'TK-F04'}),
  // Missing exact source is intentional for proposed states. The capture helper
  // counts an img without src as broken; finish on the observed chooser image.
  check('fill','#select-state',{value:'chooser'}),check('waitFor','#source-image'),
  check('assertText','#source-label',{text:'five-profile chooser'})
];
const jobs=[
  {name:'entry',url:'OPEN-REVIEW.html',full:true,actions:[check('assertText','h1',{text:'Craft'}),check('assertText','#b02',{text:'đã duyệt'}),check('assertText','#b03',{text:'NOT_REVIEWED'}),check('assertText','main',{text:'UI cơ bản đã duyệt'})]},
  {name:'main-viewer',url:`${work}/review/MAIN-R01-P2/REVIEW.html`,full:true,actions:mainActions},
  {name:'part-viewer',url:`${work}/review/PART-R01-P2/REVIEW.html`,full:true,actions:partActions},
  {name:'packaged-flow',url:`${work}/review/MAIN-R01-P2/prototype.html?state=empty`,actions:json(`${work}/checks-flow.json`)},
  {name:'packaged-error',url:`${work}/review/PART-R01-P2/prototype.html?state=dimension-error`,actions:[check('assertValue','#wall-thickness',{value:'30'}),check('assertText','#dimension-error',{text:'less than half'}),check('assertText','#dimensions-dialog',{text:'Proposed fields for review'})]}
];
const browser=[];
const requested=process.argv.find(v=>v.startsWith('--jobs='))?.slice(7).split(',');
if(requested)for(const name of requested)assert(jobs.some(j=>j.name===name),'Unknown job: '+name);
if(process.argv.includes('--capture'))for(const job of jobs.filter(j=>!requested||requested.includes(j.name))){
  const result=await capture({project:root,...job,width:1366,height:768,out:`${out}/${job.name}.png`});
  browser.push({name:job.name,status:result.status,checks:result.checks.length,report:`${out}/${job.name}.png.json`,image:result.image,metrics:result.metrics,errors:result.errors});
  process.stdout.write(JSON.stringify(browser.at(-1))+'\n');
  if(result.status!=='PASS')break;
}
const report={status:browser.some(r=>r.status!=='PASS')?'FAIL':'PASS',captured:process.argv.includes('--capture'),packages:reports,root_links:'PASS',registry:registry.screens.map(s=>({id:s.id,layout:s.layout,functions:s.functions,baseline:s.baseline_id||null})),browser};
fs.writeFileSync(path.join(root,out,'SUMMARY.json'),JSON.stringify(report,null,2)+'\n',{flag:'wx'});
process.stdout.write(JSON.stringify({out,...report},null,2)+'\n');
if(report.status!=='PASS')process.exitCode=1;
