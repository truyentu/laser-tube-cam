// Repeatable, read-only by default. --report writes a NEW report, never a package.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import {spawnSync} from 'node:child_process';
import {verifyProject} from '../docs/skills/inspire/scripts/project.mjs';

const root=process.cwd(),base='docs/drafts/tubekit/settings-layers-v1/R01';
const pkg='docs/drafts/tubekit/settings-layers-v1/review/SL-R01-P1';
const manifest=pkg+'/REVIEW_SNAPSHOT.json';
const args=process.argv.slice(2);
if(args.length&&!(args.length===2&&args[0]==='--report'))throw Error('Usage: node tools/verify-settings-layers-v1.mjs [--report NEW_PATH]');
const reportOutput=args.length?path.resolve(args[1]):null;
if(reportOutput&&(!reportOutput.startsWith(path.resolve(base)+path.sep)||fs.existsSync(reportOutput)))throw Error('Report must use a new path inside mutable authoring directory');
const expectedManifest='d10398cc4a19699990867973411fb058128e835a743e15e151317696a3aa0d52';
const read=p=>JSON.parse(fs.readFileSync(p,'utf8'));
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
const slash=p=>p.split(path.sep).join('/');
const errors=[],checks=[];
function check(label,fn){try{checks.push({label,status:'PASS',...fn()});}catch(e){errors.push(label+': '+e.message);checks.push({label,status:'FAIL',error:e.message});}}
function must(condition,message){if(!condition)throw Error(message);}
function pins(items,prefix=''){for(const a of items)must(sha(path.join(prefix,a.path))===a.sha256.toLowerCase(),'Hash drift: '+a.path);return items.length;}
function walk(dir){return fs.readdirSync(dir,{withFileTypes:true}).flatMap(e=>e.isDirectory()?walk(path.join(dir,e.name)):[slash(path.join(dir,e.name))]);}
check('Exact candidate manifest, scope and inventory',()=>{
  must(sha(manifest)===expectedManifest,'Manifest changed');const m=read(manifest);
  must(m.screen_id==='TK-LAYERS-008'&&m.baseline_id==='TK-LAYERS-008-SL-R01-P1'&&m.approval==='NOT_REVIEWED','Scope/status changed');
  pins(m.artifacts,pkg);const expected=new Set([...m.artifacts.map(a=>pkg+'/'+a.path),manifest]);
  const actual=walk(pkg);must(actual.length===expected.size&&actual.every(p=>expected.has(p)),'Candidate inventory changed');
  const d=read(pkg+'/REVIEW_DATA.json'),f=read(pkg+'/FUNCTIONS.json');
  must(d.variants.length===17&&f.functions.length===4,'State/function inventory changed');
  must(JSON.stringify(d.functions)===JSON.stringify(m.functions)&&JSON.stringify(f.functions)===JSON.stringify(m.functions),'Function maps differ');
  for(const s of m.sources)must(sha(path.join('docs',s.path))===s.sha256.toLowerCase(),'Pinned source drift: '+s.path);
  return {manifest_sha256:expectedManifest,pinned_artifacts:m.artifacts.length,total_files:actual.length,states:17,functions:4,approval:m.approval};
});
check('Prior protected bytes and complete package inventories',()=>{
  const b=read(base+'/PROTECTED-BEFORE.json');pins(b.files);
  const folders=b.files.filter(f=>/\/(?:BASELINE|REVIEW_SNAPSHOT)\.json$/.test(f.path)).map(f=>slash(path.dirname(f.path)));
  for(const folder of folders){const expected=new Set(b.files.filter(f=>f.path.startsWith(folder+'/')).map(f=>f.path)),actual=walk(folder);must(actual.length===expected.size&&actual.every(p=>expected.has(p)),'Prior inventory changed: '+folder);}
  return {files:b.files.length,prior_prepared_snapshots:b.prepared_snapshots,complete_package_inventories:folders.length};
});
check('Source evidence and original contract input pins',()=>{
  const evidence=read('docs/ui-reference/tubekit/settings-layers-v1-source/EVIDENCE-INVENTORY.json');
  const inputs=read('docs/reviews/settings-layers-v1-contract/INPUT-PINS.json');
  pins([evidence.manual_original]);
  return {source_artifacts:pins(evidence.artifacts),contract_input_pins:pins(inputs.files)};
});
check('Selected baselines registry verification',()=>{
  const v=verifyProject(root);must(v.status==='PASS',JSON.stringify(v.errors));
  return {baselines:v.checked.length,artifacts:v.checked.reduce((n,x)=>n+x.artifacts,0),errors:v.errors};
});
check('Fresh fixture model tests',()=>{
  const r=spawnSync(process.execPath,['--test','--test-reporter=tap',base+'/model.test.cjs'],{encoding:'utf8',windowsHide:true});
  must(r.status===0,(r.error?.message||'')+r.stdout+r.stderr);
  const tests=Number(r.stdout.match(/# tests (\d+)/)?.[1]),pass=Number(r.stdout.match(/# pass (\d+)/)?.[1]);
  must(tests===48&&pass===48,'Unexpected test count');return {tests,pass,fail:0,scope:'In-tab fixture model; not Qt/CAM/product acceptance'};
});
check('Selected authoring scenario, pointer and screenshot evidence',()=>{
  const q=read(base+'/QA-SUMMARY.json'),first=read(base+'/qa/scenarios-r01/REPORT.json'),rerun=read(base+'/qa/scenarios-r02/REPORT.json');
  const cases=first.results.map(r=>rerun.results.find(x=>x.id===r.id)||r);
  must(cases.length===24&&new Set(cases.map(c=>c.id)).size===24&&cases.every(c=>c.status==='PASS'&&c.failed.length===0&&c.errors.length===0),'Selected scenario failure');
  const actions=cases.reduce((n,c)=>n+c.checks,0);must(actions===318,'Action count changed');
  must(JSON.stringify(cases)===JSON.stringify(q.browser.cases),'Summary cases differ from raw evidence');
  const input=read(base+'/qa/input-r02/REPORT.json');must(input.status==='PASS'&&input.checks.length===13&&input.checks.every(c=>c.status==='PASS'),'Pointer/keyboard evidence failure');
  must(q.selected_visual_states.length===17,'Visual state count changed');
  for(const s of q.selected_visual_states){must(sha(base+'/'+s.file)===s.sha256,'Visual hash drift: '+s.state);const r=read(base+'/'+s.file+'.json');must(r.status==='PASS'&&r.image.width===1366&&r.image.height===768&&r.errors.length===0&&r.metrics.brokenImages.length===0,'Selected screen failure: '+s.state);must(r.metrics.scrollWidth<=1366&&r.metrics.scrollHeight<=768,'Unexpected page overflow: '+s.state);}
  return {unique_groups:24,actions,pointer_keyboard_checks:13,selected_state_images:17,viewing_attestation:'QA-SUMMARY.json; already opened individually during authoring'};
});
check('Prepared prototype matches tested authoring bytes',()=>{
  const files=['prototype.html','prototype.css','model.js','app.js','model.test.cjs','SPEC.md','SOURCE-NOTES.md','CONTRACT.md','FINAL-QA.md','QA-SUMMARY.json'];
  for(const f of files)must(sha(pkg+'/'+f)===sha(base+'/'+f),'Authoring/package drift: '+f);
  return {files:files.length};
});
check('Final package and local entry browser evidence',()=>{
  const packageReport=read(base+'/qa/package-r01/REPORT.json');must(packageReport.status==='PASS'&&packageReport.results.length===3&&packageReport.results.every(r=>r.status==='PASS'),'Package render failure');
  const files=['qa/package-r01/editor.png','qa/package-r01/assign.png','qa/package-r01/stale.png','qa/final-package/viewer.png','qa/final-package/entry.png','qa/final-package/assign-action.png'];
  let actions=0;const captures=files.map(file=>{const r=read(base+'/'+file+'.json');must(r.status==='PASS'&&r.errors.length===0&&r.metrics.brokenImages.length===0&&r.checks.every(c=>c.status==='PASS'),'Final capture failure: '+file);actions+=r.checks.length;return {file,sha256:sha(base+'/'+file),image:r.image,checks:r.checks.length,visual_inspection:'VIEWED_IN_MODEL_IMAGE_TOOL_DURING_AUTHORING'};});
  must(actions===28,'Final package action count changed');return {captures,additional_actions:actions,coverage_note:'Six package/entry captures, not new acceptance scenario groups'};
});
check('Current local review and checkpoint links',()=>{
  let count=0;const tested=[];
  function link(file,ref){ref=ref.replaceAll('&amp;','&');if(!ref||ref.startsWith('#')||/^(?:https?:|mailto:|data:|javascript:)/i.test(ref))return;const target=path.resolve(path.dirname(file),decodeURIComponent(ref.split(/[?#]/)[0]));must(target===root||target.startsWith(root+path.sep),'Link outside workspace: '+ref);must(fs.existsSync(target)||target===reportOutput,'Missing link in '+file+': '+ref);count++;}
  for(const file of ['OPEN-REVIEW.html','docs/drafts/INDEX.html',...walk(pkg).filter(p=>p.endsWith('.html'))]){const txt=fs.readFileSync(file,'utf8');for(const m of txt.matchAll(/\b(?:href|src)\s*=\s*["']([^"']+)["']/gi))link(file,m[1]);tested.push(file);}
  for(const file of ['docs/ui-inspire/CURRENT.md','docs/PROJECT_STATUS.md','docs/plan-tubekit-settings-layers-v1.md','docs/HANDOFF-SETTINGS-LAYERS-V1-R01.md']){let txt=fs.readFileSync(file,'utf8');if(file.endsWith('PROJECT_STATUS.md'))txt=txt.split('## Previous checkpoint')[0];for(const m of txt.matchAll(/\[[^\]]+\]\(([^)]+)\)/g))link(file,m[1]);tested.push(file);}
  const data=read(pkg+'/REVIEW_DATA.json');for(const v of data.variants)for(const ref of [v.source?.image,v.draft?.html,v.draft?.image])if(ref)link(pkg+'/REVIEW_DATA.json',ref);
  return {files:tested,local_references:count,scope:'Current entry/index, all candidate HTML, review variants, latest checkpoint links; historical status excluded'};
});
const report={schema_version:1,checked_at:new Date().toISOString(),status:errors.length?'FAIL':'PASS',candidate:pkg,checks,errors,limits:['No new browser/native captures or source observation in final read-only verification','Historical visual inspection attestations do not establish native/product parity','No Qt/src upgrade, real solver, disk codec, hardware or product build/tests'],checkpoint_pins:['docs/ui-inspire/CURRENT.md','docs/PROJECT_STATUS.md','docs/plan-tubekit-settings-layers-v1.md','docs/HANDOFF-SETTINGS-LAYERS-V1-R01.md'].map(p=>({path:p,sha256:sha(p)}))};
if(reportOutput){fs.writeFileSync(reportOutput,JSON.stringify(report,null,2)+'\n',{flag:'wx'});must(fs.existsSync(reportOutput),'New report was not created');}
console.log(JSON.stringify(report,null,2));process.exitCode=errors.length?1:0;
