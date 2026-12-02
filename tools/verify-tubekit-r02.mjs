import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import crypto from 'node:crypto';
import {fileURLToPath} from 'node:url';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';
import {verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..'),base='docs/drafts/tubekit/B01/R02';
const at=p=>path.join(root,p),read=p=>JSON.parse(fs.readFileSync(at(p),'utf8'));
const put=(p,v)=>{fs.mkdirSync(path.dirname(at(p)),{recursive:true});fs.writeFileSync(at(p),JSON.stringify(v,null,2)+'\n');};
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(at(p))).digest('hex').toUpperCase();
const c=(type,selector,extra={})=>({type,selector,...extra}),click=s=>c('click',s),fill=(s,value)=>c('fill',s,{value}),text=(s,text)=>c('assertText',s,{text}),value=(s,value)=>c('assertValue',s,{value}),hidden=s=>c('assertHidden',s);
const flow=[text('#empty-library','No parts'),click('#entry-standard'),click('#chooser-cancel'),hidden('#standard-dialog'),text('#empty-library','No parts'),
click('#entry-standard'),click('#profile-circle'),value('#outside-diameter','100'),fill('#outside-diameter','0'),click('#diameter-next'),text('#diameter-error','Proposed validation'),hidden('#parameters-dialog'),click('#diameter-cancel'),hidden('#part-library'),
click('#entry-standard'),click('#profile-circle'),fill('#outside-diameter','60'),click('#diameter-next'),value('#part-length','100'),fill('#part-length','300'),click('#left-x-axis'),fill('#left-x-angle','15'),click('#parameters-back'),value('#outside-diameter','60'),click('#diameter-next'),value('#part-length','300'),value('#left-x-angle','15'),fill('#wall-thickness','30'),click('#create-part'),text('#parameter-error','less than half'),hidden('#part-library'),fill('#wall-thickness','2'),fill('#left-x-angle','90'),click('#create-part'),text('#parameter-error','End angle'),fill('#left-x-angle','0'),click('#parameters-cancel'),hidden('#part-library'),
click('#entry-standard'),click('#profile-circle'),value('#outside-diameter','100'),click('#diameter-next'),value('#part-length','100'),click('#create-part'),text('#part-name-button','Circle D100'),text('#part-spec','L 100 mm'),c('waitFor','#tube-scene'),hidden('#parameters-dialog'),fill('#requested-quantity','0'),text('#quantity-error','whole quantity'),value('#requested-quantity','1'),fill('#requested-quantity','3'),text('#library-summary','3 requested'),click('#select-start-contour'),text('#selection-badge','1 contour'),
click('#add-menu'),text('#add-parts-menu','Add standard part'),click('#menu-standard'),click('#profile-circle'),click('#diameter-next'),fill('#part-length','999'),click('#parameters-cancel'),text('#part-spec','L 100 mm'),value('#requested-quantity','3'),text('#selection-badge','1 contour'),
click('#add-menu'),click('#menu-standard'),click('#profile-circle'),click('#diameter-next'),click('#create-part'),text('#info-title','Single-part review'),click('#info-ok'),value('#requested-quantity','3'),text('#part-spec','L 100 mm'),
click('#viewport'),hidden('#selection-badge'),click('#tool-select'),click('#select-all'),text('#selection-badge','2 contour'),click('#tool-select'),click('#clear-selection'),hidden('#selection-badge'),click('#tool-file'),click('#new-project'),click('#new-cancel'),value('#requested-quantity','3'),text('#part-spec','L 100 mm')];
const branches=[click('#profile-circle'),click('#diameter-back'),text('#standard-dialog','Rectangle'),click('[data-profile="Square"]'),text('#info-message','outside this Circle review'),click('#info-ok'),text('#standard-dialog','Circle'),click('#chooser-cancel'),click('#tool-file'),click('#new-project'),text('#empty-library','No parts')];
if(process.argv.includes('--capture')){
 const results=[],runId=new Date().toISOString().replace(/[-:.]/g,'');
 const run=async(name,url,out,actions=[])=>{const r=await capture({project:root,url,out,width:1366,height:768,actions});const item={name,status:r.status,checks:r.checks.length,failed:r.checks.filter(x=>x.status!=='PASS'),errors:r.errors,report:path.relative(root,r.output).replaceAll('\\','/')+'.json',image:path.relative(root,r.output).replaceAll('\\','/')};results.push(item);console.log(JSON.stringify(item));assert.equal(r.status,'PASS');assert.equal(r.metrics.scrollWidth,1366);assert.equal(r.metrics.scrollHeight,768);};
 put(base+'/checks-flow.json',flow);put(base+'/checks-branches.json',branches);
 await run('creation/Back/Cancel/error/selection',base+'/prototype.html?state=empty',`debug_output/tubekit-r02-${runId}/flow.png`,flow);
 await run('chooser/back/deferred profile',base+'/prototype.html?state=chooser',`debug_output/tubekit-r02-${runId}/branches.png`,branches);
 for(const state of ['empty','chooser','diameter','parameters','diameter-error','parameter-error','loaded','selected','add-menu'])await run(state,base+'/prototype.html?state='+state,base+'/screens/'+state+'-R02.png');
 put(base+'/CAPTURE-REPORT.json',{revision:'B01-R02',status:'PASS',results,visual_inspection:'Record actual openings in VERIFICATION.md'});
}else{
 const reports=[];
 for(const suffix of ['MAIN-R01-P2','PART-R01-P2','MAIN-R02-P1','PART-R02-P1']){
  const dir='docs/drafts/tubekit/B01/review/'+suffix,m=read(dir+'/REVIEW_SNAPSHOT.json'),d=read(dir+'/REVIEW_DATA.json');assert.equal(m.approval,'NOT_REVIEWED');
  for(const a of m.artifacts)assert.equal(sha(dir+'/'+a.path),a.sha256.toUpperCase(),'Hash drift '+suffix+'/'+a.path);
  const walk=p=>fs.readdirSync(p,{withFileTypes:true}).flatMap(x=>x.isDirectory()?walk(path.join(p,x.name)):[path.join(p,x.name)]);
  assert.deepEqual(walk(at(dir)).map(p=>path.relative(at(dir),p).replaceAll('\\','/')).sort(),m.artifacts.map(a=>a.path).concat('REVIEW_SNAPSHOT.json').sort());
  const embedded=JSON.parse(fs.readFileSync(at(dir+'/REVIEW.html'),'utf8').match(/<script id="inspire-data" type="application\/json">([\s\S]*?)<\/script>/)[1]);assert.deepEqual(embedded.data,d);assert.deepEqual(read(dir+'/FUNCTIONS.json').functions,m.functions);assert.deepEqual(d.functions,m.functions);
  for(const s of m.sources)assert.equal(sha('docs/'+s.path),s.sha256.toUpperCase());
  for(const v of d.variants)for(const url of [v.source?.image,v.source?.page,v.draft?.image,v.draft?.html].filter(Boolean)){assert(!/^[a-z]+:/i.test(url));const p=path.resolve(at(dir),decodeURIComponent(url.split(/[?#]/)[0]));assert(!path.relative(root,p).startsWith('..'));assert(fs.statSync(p).isFile());}
  reports.push({package:suffix,hashes:'PASS',inventory:'PASS',links:'PASS',artifacts:m.artifacts.length,variants:d.variants.length,functions:m.functions.length});
 }
 const registry=JSON.parse(fs.readFileSync(at('docs/APPROVALS.md'),'utf8').match(/<!-- APPROVAL_REGISTRY -->\s*```json\s*([\s\S]*?)```/)[1]);
 const approvalIntegrity=verifyProject(root);assert.equal(approvalIntegrity.status,'PASS',JSON.stringify(approvalIntegrity));
 for(const s of registry.screens.filter(s=>['TK-MAIN-001','TK-PART-001'].includes(s.id))){assert.equal(s.functions,'NOT_REVIEWED');assert(s.draft.endsWith('-R02-P1/REVIEW.html'));assert.deepEqual(s.approved_function_ids||[],[]);
  if(s.baseline){assert.equal(s.layout,'APPROVED');const folder=path.posix.dirname('docs/'+s.baseline),b=read('docs/'+s.baseline),data=read(folder+'/'+b.review_data);assert.deepEqual(data.variants.map(v=>v.state),s.layout_scope.states);assert(s.pending_layout_states.every(x=>!s.layout_scope.states.includes(x)));const origin='docs/drafts/tubekit/B01/review/'+(s.id==='TK-MAIN-001'?'MAIN':'PART')+'-R02-P1';for(const v of data.variants)assert.equal(sha(folder+'/'+v.draft.image),sha(origin+'/'+v.draft.image),'Approved layout differs from reviewed R02');
  }else assert.equal(s.layout,'NOT_REVIEWED');
 }
 for(const file of ['OPEN-REVIEW.html','docs/PROJECT_GUIDE.md'])for(const m of fs.readFileSync(at(file),'utf8').matchAll(/(?:href|src)="([^"#]+)"/g)){const p=path.resolve(path.dirname(at(file)),decodeURIComponent(m[1].split(/[?#]/)[0]));assert(fs.statSync(p).isFile(),'Missing entry link '+m[1]);}
 const obs=read('docs/ui-reference/tubekit/B01-R02-source/OBSERVATIONS.json');for(const i of obs.images)assert.equal(sha('docs/ui-reference/tubekit/B01-R02-source/'+i.file),i.sha256);
 console.log(JSON.stringify({status:'PASS',packages:reports,approvalIntegrity,registry:registry.screens.map(s=>({id:s.id,layout:s.layout,functions:s.functions,layout_scope:s.layout_scope||null,pending_layout_states:s.pending_layout_states||[]})),sources:obs.images.length},null,2));
}
