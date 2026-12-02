import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import assert from 'node:assert/strict';
import {readRegistry,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const read=p=>JSON.parse(fs.readFileSync(p,'utf8'));
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const walk=p=>fs.readdirSync(p,{withFileTypes:true}).flatMap(x=>x.isDirectory()?walk(path.join(p,x.name)):[path.join(p,x.name)]);
const local=(base,url)=>{assert(!/^[a-z]+:|^\/\//i.test(url),'Unexpected remote reference');const p=path.resolve(base,decodeURIComponent(url.split(/[?#]/)[0]));assert(!path.relative(path.resolve(base),p).startsWith('..'),'Snapshot reference escapes package');assert(fs.statSync(p).isFile());return p;};
const registry=readRegistry(process.cwd()).registry;
const scopes=[['B04','NEST','TK-NEST-004',9,6],['B05','SORT','TK-SORT-005',7,5],['B06','FILES','TK-FILES-006',10,5]];
const checked=[];
for(const [batch,key,id,states,functions] of scopes){
 const base=`docs/drafts/tubekit/${batch}/review/${key}-R01-P1`,m=read(base+'/REVIEW_SNAPSHOT.json'),d=read(base+'/REVIEW_DATA.json');
 assert.equal(m.screen_id,id);assert.equal(m.baseline_id,id+'-'+batch+'-R01-P1');assert.equal(m.approval,'NOT_REVIEWED');
 assert.equal(d.variants.length,states);assert.equal(d.functions.length,functions);assert.deepEqual(d.functions,m.functions);assert.deepEqual(read(base+'/FUNCTIONS.json').functions,m.functions);
 assert.deepEqual(walk(base).map(p=>path.relative(base,p).replaceAll('\\','/')).sort(),m.artifacts.map(a=>a.path).concat('REVIEW_SNAPSHOT.json').sort());
 for(const a of m.artifacts)assert.equal(sha(local(base,a.path)),a.sha256.toUpperCase(),'Snapshot drift: '+batch+'/'+a.path);
 for(const s of m.sources)assert.equal(sha('docs/'+s.path),s.sha256.toUpperCase(),'Source pin drift');
 const embedded=JSON.parse(fs.readFileSync(base+'/REVIEW.html','utf8').match(/<script id="inspire-data" type="application\/json">([\s\S]*?)<\/script>/)[1]);assert.deepEqual(embedded.data,d);
 const ids=new Set(d.functions.map(f=>f.id));
 for(const v of d.variants){assert.equal(v.language,'en-US');for(const id of v.function_ids)assert(ids.has(id));for(const url of [v.draft.html,v.draft.image,v.source.image,v.source.page])local(base,url);const png=fs.readFileSync(base+'/'+v.draft.image);assert.equal(png.readUInt32BE(16),1366);assert.equal(png.readUInt32BE(20),768);}
 const obs=read(base+'/source/OBSERVATIONS.json');assert.equal(obs.images.length,23);assert.equal(obs.manual.physical_pages.length,10);for(const i of obs.images)assert.equal(sha(base+'/source/'+i.file),i.sha256.toUpperCase());
 const entry=registry.screens.find(x=>x.id===id);
 if(batch==='B04'){assert.equal(entry.layout,'APPROVED');assert.equal(entry.functions,'APPROVED');assert.equal(entry.baseline_id,'TK-NEST-004-B04-R02-P1');}
 else if(batch==='B05'){assert.equal(entry.layout,'APPROVED');assert.equal(entry.functions,'APPROVED');assert.equal(entry.baseline_id,'TK-SORT-005-B05-R02-P1');}
 else{assert.equal(entry.layout,'APPROVED');assert.equal(entry.functions,'APPROVED');assert.equal(entry.draft_review,'APPROVED');assert.equal(entry.baseline_id,'TK-FILES-006-B06-R02-P1');}
 const draft=batch==='B04'?'drafts/tubekit/B04/review/NEST-R02-P1/REVIEW.html':batch==='B05'&&fs.existsSync('docs/drafts/tubekit/B05/review/SORT-R02-P1/REVIEW_SNAPSHOT.json')?'drafts/tubekit/B05/review/SORT-R02-P1/REVIEW.html':batch==='B06'&&fs.existsSync('docs/drafts/tubekit/B06/review/FILES-R02-P1/REVIEW_SNAPSHOT.json')?'drafts/tubekit/B06/review/FILES-R02-P1/REVIEW.html':base.replace('docs/','')+'/REVIEW.html';assert.equal(entry.draft,draft);
 checked.push({batch,states,functions,artifacts:m.artifacts.length});
}
for(const file of ['OPEN-REVIEW.html','docs/drafts/INDEX.html',...scopes.map(([b,k])=>`docs/drafts/tubekit/${b}/review/${k}-R01-P1/REVIEW.html`)]){
 for(const link of fs.readFileSync(file,'utf8').matchAll(/(?:href|src)="([^"#]+)"/g)){assert(!/^[a-z]+:/i.test(link[1]));const target=path.resolve(path.dirname(file),decodeURIComponent(link[1].split(/[?#]/)[0]));assert(fs.statSync(target).isFile(),'Broken link: '+link[1]);}
}
const q=read('docs/drafts/tubekit/B04-B06/R01/FINAL-QA-REPORT.json');assert.equal(q.status,'PASS');assert.equal(q.results.length,16);assert(q.results.every(r=>r.status==='PASS'&&r.errors.length===0));assert.equal(q.steps,q.results.reduce((n,r)=>n+r.checks,0));
const approved=verifyProject(process.cwd());assert.equal(approved.status,'PASS',JSON.stringify(approved));assert.equal(approved.checked.length,9);
console.log(JSON.stringify({status:'PASS',scope:'Preserved R01 snapshots; selected B04 is now R02 (verify separately)',packages:checked,variants:26,functions:16,archived_package_qa_steps:q.steps,archived_package_qa_scenarios:q.results.length,source_images:23,manual_pages:10,hashes:'PASS',inventory:'PASS',links:'PASS',active_approved_baselines:approved.checked},null,2));
