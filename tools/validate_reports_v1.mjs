// Read-only repeatable audit; writes only a NEW explicit evidence receipt, if provided.
import fs from 'node:fs';import path from 'node:path';import crypto from 'node:crypto';import {verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const pkg='docs/drafts/tubekit/reports-v1/review/RP-R01-P1',read=p=>fs.readFileSync(p,'utf8'),hash=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const snapshot=JSON.parse(read(pkg+'/REVIEW_SNAPSHOT.json')),errors=[];
const files=p=>fs.readdirSync(p,{withFileTypes:true}).flatMap(e=>e.isDirectory()?files(path.join(p,e.name)):[path.relative(pkg,path.join(p,e.name)).replaceAll('\\','/')]);
for(const a of snapshot.artifacts)if(hash(pkg+'/'+a.path)!==a.sha256.toUpperCase())errors.push('Artifact drift '+a.path);
const actual=files(pkg).filter(p=>p!=='REVIEW_SNAPSHOT.json');if(actual.length!==snapshot.artifacts.length||actual.some(p=>!snapshot.artifacts.some(a=>a.path===p)))errors.push('Snapshot inventory changed');
for(const s of snapshot.sources)if(hash('docs/'+s.path)!==s.sha256.toUpperCase())errors.push('Source drift '+s.id);
const localLinks=[];
for(const p of [pkg+'/REVIEW.html',pkg+'/prototype.html',pkg+'/review-tools.html','OPEN-REPORTS-REVIEW.html']){
 for(const m of read(p).matchAll(/(?:href|src)\s*=\s*["']([^"']+)["']/g)){
  const url=m[1];if(/^[a-z]+:|^#/.test(url))continue;const dest=path.resolve(path.dirname(p),decodeURIComponent(url.split(/[?#]/)[0]));localLinks.push({from:p,url});if(!fs.existsSync(dest))errors.push('Missing link '+p+' '+url);
 }
}
const data=JSON.parse(read(pkg+'/REVIEW_DATA.json'));
for(const v of data.variants)for(const [key,obj]of [['source',v.source],['draft',v.draft]])for(const [field,url]of Object.entries(obj||{}))if(['image','page','html'].includes(field)){const target=path.resolve(pkg,url.split(/[?#]/)[0]);if(!target.startsWith(path.resolve(pkg)+path.sep)||!fs.existsSync(target))errors.push('Unlisted variant path '+v.id+' '+url);}
const integrity=verifyProject('.');errors.push(...integrity.errors);
const pins=JSON.parse(read(pkg+'/BASELINE-PINS.json'));for(const p of pins.registry)if(hash(p.path)!==p.sha256.toUpperCase())errors.push('Selected baseline/registry drift '+p.path);
const qa='debug_output/reports-v1-20261113';for(const name of ['029-package-viewer.png.json','030-package-simple.png.json','031-review-entry.png.json','package-qa/SUPPLEMENTAL.json'])if(JSON.parse(read(qa+'/'+name)).status!=='PASS')errors.push('Delivery browser QA failure '+name);
const binary='out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r40.exe';const r40=hash(binary);if(r40!=='E90C55EA2F2C93A28A136DD2D911992DFC26CFEE3E6B15C312BCBA55CA599948')errors.push('Current Qt R40 binary changed');
const result={status:errors.length?'FAIL':'PASS',errors,snapshot_sha256:hash(pkg+'/REVIEW_SNAPSHOT.json'),artifact_count:snapshot.artifacts.length,variant_count:data.variants.length,function_count:data.functions.length,local_links:localLinks.length,selected_baselines:integrity.checked.length,baseline_integrity:integrity.status,R40_sha256:r40,package_browser_images_viewed:['029-package-viewer.png','030-package-simple.png','031-review-entry.png'],native_capture:'UNVERIFIED',design_approval:'NOT_REVIEWED',Qt_reports:'NOT_IMPLEMENTED'};
if(process.argv[2]){const out=process.argv[2];if(!out.startsWith('debug_output/reports-v1-20261113/')||fs.existsSync(out))throw Error('New scoped receipt path required');fs.writeFileSync(out,JSON.stringify(result,null,2)+'\n');}
console.log(JSON.stringify(result,null,2));process.exitCode=errors.length?1:0;
