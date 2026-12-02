import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import assert from 'node:assert/strict';
import {readRegistry,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const read=p=>JSON.parse(fs.readFileSync(p,'utf8'));
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const walk=p=>fs.readdirSync(p,{withFileTypes:true}).flatMap(x=>x.isDirectory()?walk(path.join(p,x.name)):[path.join(p,x.name)]);
const local=(base,url)=>{assert(!/^[a-z]+:|^\/\//i.test(url));const p=path.resolve(base,decodeURIComponent(url.split(/[?#]/)[0]));assert(!path.relative(path.resolve(base),p).startsWith('..'));assert(fs.statSync(p).isFile());return p;};
const base='docs/drafts/tubekit/B04/review/NEST-R02-P1',m=read(base+'/REVIEW_SNAPSHOT.json'),d=read(base+'/REVIEW_DATA.json');
assert.equal(m.approval,'NOT_REVIEWED');assert.equal(m.baseline_id,'TK-NEST-004-B04-R02-P1');assert.equal(d.variants.length,11);assert.equal(d.functions.length,6);
assert.deepEqual(d.functions,m.functions);assert.deepEqual(read(base+'/FUNCTIONS.json').functions,m.functions);
for(const a of m.artifacts)assert.equal(sha(local(base,a.path)),a.sha256.toUpperCase(),'Package drift: '+a.path);
assert.deepEqual(walk(base).map(p=>path.relative(base,p).replaceAll('\\','/')).sort(),m.artifacts.map(a=>a.path).concat('REVIEW_SNAPSHOT.json').sort());
for(const s of m.sources)assert.equal(sha('docs/'+s.path),s.sha256.toUpperCase());
const embedded=JSON.parse(fs.readFileSync(base+'/REVIEW.html','utf8').match(/<script id="inspire-data" type="application\/json">([\s\S]*?)<\/script>/)[1]);assert.deepEqual(embedded.data,d);
for(const v of d.variants){assert.equal(v.language,'en-US');for(const u of [v.source.image,v.source.page,v.draft.html,v.draft.image])local(base,u);const p=fs.readFileSync(base+'/'+v.draft.image);assert.equal(p.readUInt32BE(16),1366);assert.equal(p.readUInt32BE(20),768);}
const obs=read(base+'/source/OBSERVATIONS.json');assert.equal(obs.images.length,36);assert.deepEqual(obs.manual.physical_pages,[62,63,64,65]);
for(const i of obs.images){assert.equal(i.viewed,true);assert.equal(sha(base+'/source/'+i.file),i.sha256.toUpperCase());}
const q=read(base+'/CAPTURE-REPORT.json');assert.equal(q.status,'PASS');assert.equal(q.steps,68);assert.equal(q.results.length,16);assert(q.results.every(x=>x.status==='PASS'&&x.errors.length===0));
const toolbar=fs.readFileSync(base+'/flow.js','utf8').match(/const states=(\[[^\n]+?\]);/)[1];assert.deepEqual(JSON.parse(toolbar.replaceAll("'",'"')),d.variants.map(v=>v.state));
const r=readRegistry(process.cwd()).registry,selected=r.screens.find(x=>x.id==='TK-NEST-004');assert.equal(selected.draft,base.replace('docs/','')+'/REVIEW.html');assert.equal(selected.layout,'APPROVED');assert.equal(selected.functions,'APPROVED');assert.equal(selected.baseline_id,m.baseline_id);
const frozen='docs/approved/TK-NEST-004/B04-R02-P1';
for(const a of m.artifacts)assert.equal(sha(frozen+'/'+a.path),a.sha256.toUpperCase(),'Frozen bytes differ from reviewed B04: '+a.path);
assert.equal(sha(frozen+'/REVIEW_SNAPSHOT.json'),sha(base+'/REVIEW_SNAPSHOT.json'));
const old=[];
for(const [batch,key]of [['B04','NEST'],['B05','SORT'],['B06','FILES']]){const dir=`docs/drafts/tubekit/${batch}/review/${key}-R01-P1`,snapshot=read(dir+'/REVIEW_SNAPSHOT.json');for(const a of snapshot.artifacts)assert.equal(sha(dir+'/'+a.path),a.sha256.toUpperCase(),'Preserved R01 drift');assert.equal(walk(dir).length,snapshot.artifacts.length+1);old.push({batch,artifacts:snapshot.artifacts.length});}
for(const file of ['OPEN-REVIEW.html','docs/drafts/INDEX.html',base+'/REVIEW.html'])for(const link of fs.readFileSync(file,'utf8').matchAll(/(?:href|src)="([^"#]+)"/g)){assert(!/^[a-z]+:/i.test(link[1]));assert(fs.statSync(path.resolve(path.dirname(file),decodeURIComponent(link[1].split(/[?#]/)[0]))).isFile());}
const approved=verifyProject(process.cwd());assert.equal(approved.status,'PASS',JSON.stringify(approved));assert.equal(approved.checked.length,9);
const finalFile='docs/drafts/tubekit/B04/R02/FINAL-PACKAGE-QA.json';let packaged=null;
if(fs.existsSync(finalFile)){packaged=read(finalFile);assert.equal(packaged.status,'PASS');assert.equal(packaged.steps,97);assert.equal(packaged.results.length,8);assert(packaged.results.every(r=>r.status==='PASS'&&r.errors.length===0));for(const r of packaged.results)assert(fs.statSync(r.image).isFile());}
console.log(JSON.stringify({status:'PASS',candidate:base,states:11,contracts:6,artifacts:m.artifacts.length,source_images:36,manual_pages:4,authoring_steps:68,package_steps:packaged?.steps??'NOT_RUN',hashes:'PASS',inventory:'PASS',links:'PASS',preserved_R01:old,active_baselines:approved.checked},null,2));
