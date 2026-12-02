import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import assert from 'node:assert/strict';
import {verifyProject,readRegistry} from '../docs/skills/inspire/scripts/project.mjs';
const root=process.cwd(),read=p=>JSON.parse(fs.readFileSync(p,'utf8')),sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const reports=[];
for(const [scope,id,count]of [['IMPORT','TK-IMPORT-001',7],['PROFILES','TK-PROFILES-002',12]]){
 const dir='docs/drafts/tubekit/B02/review/'+scope+'-R01-P1',m=read(dir+'/REVIEW_SNAPSHOT.json'),d=read(dir+'/REVIEW_DATA.json');assert.equal(m.approval,'NOT_REVIEWED');assert.equal(d.screen_id,id);assert.equal(d.variants.length,count);assert.equal(d.functions.length,5);
 for(const a of m.artifacts)assert.equal(sha(dir+'/'+a.path),a.sha256.toUpperCase(),'Pinned B02 byte drift: '+a.path);
 const walk=p=>fs.readdirSync(p,{withFileTypes:true}).flatMap(x=>x.isDirectory()?walk(path.join(p,x.name)):[path.join(p,x.name)]);
 assert.deepEqual(walk(dir).map(p=>path.relative(dir,p).replaceAll('\\','/')).sort(),m.artifacts.map(a=>a.path).concat('REVIEW_SNAPSHOT.json').sort());
 assert.deepEqual(d.functions,m.functions);assert.deepEqual(read(dir+'/FUNCTIONS.json').functions,m.functions);
 const embedded=JSON.parse(fs.readFileSync(dir+'/REVIEW.html','utf8').match(/<script id="inspire-data" type="application\/json">([\s\S]*?)<\/script>/)[1]);assert.deepEqual(embedded.data,d);
 for(const s of m.sources)assert.equal(sha('docs/'+s.path),s.sha256.toUpperCase());
 for(const v of d.variants){assert.equal(v.language,'en-US');const png=fs.readFileSync(dir+'/'+v.draft.image);assert.equal(png.readUInt32BE(16),1366);assert.equal(png.readUInt32BE(20),768);for(const url of [v.source.image,v.source.page,v.draft.image,v.draft.html]){const target=path.resolve(dir,decodeURIComponent(url.split(/[?#]/)[0]));assert(!path.relative(path.resolve(dir),target).startsWith('..'));assert(fs.statSync(target).isFile());}}
 const qa=read(dir+'/CAPTURE-REPORT.json');assert.equal(qa.status,'PASS');assert.equal(qa.actions,90);assert.equal(qa.results.length,23);assert(qa.results.every(x=>x.status==='PASS'&&!x.errors.length));
 const obs=read(dir+'/source/OBSERVATIONS.json');assert.equal(obs.images.length,19);for(const i of obs.images)assert.equal(sha(dir+'/source/'+i.file),i.sha256);for(const f of obs.fixtures)assert.equal(sha(dir+'/fixtures/'+path.basename(f.path)),f.sha256);
 const entry=readRegistry(root).registry.screens.find(s=>s.id===id);assert.equal(entry.layout,'APPROVED');assert.equal(entry.functions,'APPROVED');assert.equal(entry.baseline_id,id+'-B02-R01-P1');assert.deepEqual(entry.approved_function_ids,d.functions.map(f=>f.id));assert.deepEqual(entry.unreviewed_function_ids,[]);assert.equal(entry.draft,dir.replace(/^docs\//,'')+'/REVIEW.html');
 const approvedDir=path.dirname('docs/'+entry.baseline),baseline=read('docs/'+entry.baseline);assert.equal(baseline.implementation_verified,false);assert.equal(baseline.approval.actor,'user');assert.equal(baseline.approval.decision,'duyệt,Batch tiếp theo là **B03 Craft**, rồi Nest → Sort/Simulation → Files/Export.');assert.deepEqual(baseline.functions,m.functions);
 for(const a of m.artifacts)assert.equal(sha(approvedDir+'/'+a.path),a.sha256.toUpperCase(),'Approved B02 differs from presented candidate: '+a.path);
 assert.equal(sha(approvedDir+'/REVIEW_SNAPSHOT.json'),sha(dir+'/REVIEW_SNAPSHOT.json'));
 reports.push({id,variants:count,functions:5,artifacts:m.artifacts.length,hashes:'PASS',inventory:'PASS',links:'PASS',demo_actions:90});
}
for(const file of ['OPEN-REVIEW.html','docs/PROJECT_GUIDE.md','docs/drafts/INDEX.html'])for(const m of fs.readFileSync(file,'utf8').matchAll(/(?:href|src)="([^"#]+)"/g)){assert(!/^[a-z]+:/i.test(m[1]));const target=path.resolve(path.dirname(file),decodeURIComponent(m[1].split(/[?#]/)[0]));assert(fs.statSync(target).isFile(),'Missing entry link '+m[1]);}
const approved=verifyProject(root);assert.equal(approved.status,'PASS',JSON.stringify(approved));assert.equal(approved.checked.filter(x=>['TK-MAIN-001','TK-PART-001','TK-IMPORT-001','TK-PROFILES-002'].includes(x.screen)).length,4);
console.log(JSON.stringify({status:'PASS',reports,active_approval_integrity:approved},null,2));
