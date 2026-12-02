// Read-only verification of the explicit R02 approval; optional new report, never replace old pins.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import {guard, verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const root = process.cwd(), errors = [];
const read = p => JSON.parse(fs.readFileSync(p, 'utf8'));
const sha = p => crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
const equal = (a,b) => JSON.stringify(a) === JSON.stringify(b);
const check = (ok,message) => { if (!ok) errors.push(message); };
const registry = p => JSON.parse(fs.readFileSync(p,'utf8').match(/<!-- APPROVAL_REGISTRY -->\s*```json\s*([\s\S]*?)\s*```/)[1]);
const decisionFile = 'docs/approval-decisions/2026-11-11-settings-layers-v1-r02.json';
const decision = read(decisionFile), current = registry('docs/APPROVALS.md');
const expected = 'aaa6bea83dc10b3d36e2817597f710f7c2a96a17d8afe4ede6073a00ec6ad59e';
const prepared = 'docs/drafts/tubekit/settings-layers-v1/review/SL-R02-P1';
const snapshot = read(prepared+'/REVIEW_SNAPSHOT.json'), data = read(prepared+'/REVIEW_DATA.json');
check(sha(prepared+'/REVIEW_SNAPSHOT.json') === expected && decision.prepared_manifest_sha256 === expected, 'Prepared manifest hash drift');
check(decision.actor === 'user' && decision.date === '2026-11-11' && decision.quote === 'ok,duyệt R02', 'Decision identity mismatch');
check(equal(data.variants.map(v=>v.id),decision.layout_variant_ids) && data.variants.length === 17, 'Layout decision differs from exact package');
check(decision.layout === true && decision.function_map === true && equal(snapshot.functions.map(f=>f.id),decision.function_ids), 'Function decision differs');
const pinsets = ['docs/drafts/tubekit/settings-layers-v1/R02/PROTECTED-BEFORE.json','docs/drafts/tubekit/settings-layers-v1/R01/PROTECTED-BEFORE.json'];
const protectedReports = pinsets.map(file => {
  const pins = read(file).files; let unchanged = 0, registryChange = 0;
  for (const pin of pins) {
    try {
      if (sha(pin.path) === pin.sha256.toLowerCase()) unchanged++;
      else if (pin.path === 'docs/APPROVALS.md') registryChange++;
      else errors.push('Protected drift: '+pin.path);
    } catch(error) { errors.push(error.message); }
  }
  return {pinset:file,total:pins.length,unchanged,explicit_registry_changes:registryChange};
});
const oldHash = read(pinsets[0]).files.find(p=>p.path==='docs/APPROVALS.md').sha256.toLowerCase();
const priorFile = fs.readdirSync('docs/approval-history').map(p=>'docs/approval-history/'+p).find(p=>sha(p)===oldHash);
check(Boolean(priorFile),'Exact previous registry not preserved in approval history');
if (priorFile) {
  const old = registry(priorFile), priorScreens = current.screens.filter(s=>s.id!==decision.screen_id);
  check(equal(old.screens,priorScreens),'Previous selected baselines changed');
  check(equal(old.history,current.history.slice(0,-1)),'Previous registry history changed');
  check(equal(current.history.at(-1),{screen:decision.screen_id,baseline_id:decision.baseline_id,date:decision.date,quote:decision.quote,scope:decision.scope}),'New registry history differs from decision');
  const omitMutable = r => Object.fromEntries(Object.entries(r).filter(([k])=>!['screens','history','updated'].includes(k)));
  check(equal(omitMutable(old),omitMutable(current)),'Unexpected registry metadata change');
}
const sources = read('docs/ui-reference/tubekit/settings-layers-v1-source/EVIDENCE-INVENTORY.json').artifacts;
for (const p of sources) check(sha(p.path)===p.sha256.toLowerCase(),'Source drift: '+p.path);
for (const p of snapshot.artifacts) check(sha(prepared+'/'+p.path)===p.sha256.toLowerCase(),'Prepared drift: '+p.path);
const entry = current.screens.find(s=>s.id===decision.screen_id);
check(entry?.baseline_id===decision.baseline_id && entry.layout==='APPROVED' && entry.functions==='APPROVED','Selected scope mismatch');
const baselineFile = 'docs/'+entry.baseline, frozenDir = path.dirname(baselineFile), baseline = read(baselineFile);
check(equal(baseline.approved_function_ids,decision.function_ids) && baseline.unreviewed_function_ids.length===0,'Approved function inventory mismatch');
check(baseline.approval.decision===decision.quote && baseline.approval.scope===decision.scope && baseline.implementation_verified===false,'Baseline approval/implementation boundary mismatch');
check(equal(baseline.artifacts.slice(0,-1),snapshot.artifacts) && baseline.artifacts.at(-1).sha256.toLowerCase()===expected,'Freeze manifest chain mismatch');
for (const p of baseline.artifacts) check(sha(frozenDir+'/'+p.path)===sha(prepared+'/'+p.path),'Freeze copy mismatch: '+p.path);
const selected = verifyProject(root); check(selected.status==='PASS','Selected baseline integrity failed: '+selected.errors.join('; '));
let links = 0;
const html = [...snapshot.artifacts.filter(p=>p.path.endsWith('.html')).flatMap(p=>[prepared+'/'+p.path,frozenDir+'/'+p.path]),'OPEN-REVIEW.html','docs/drafts/INDEX.html','docs/approved-view/TK-LAYERS-008.html'];
for (const file of html) for (const match of fs.readFileSync(file,'utf8').matchAll(/(?:href|src)="([^"]+)"/g)) {
  const url = match[1]; if (url.startsWith('#') || /^[a-z]+:/i.test(url)) continue;
  try { check(fs.existsSync(guard(root,path.resolve(path.dirname(file),decodeURIComponent(url.split(/[?#]/)[0])))),'Broken link: '+file+' -> '+url); } catch(error) { errors.push(error.message); }
  links++;
}
const report = {checked_at:new Date().toISOString(),status:errors.length?'FAIL':'PASS',scope:'Explicit design approval and byte/link integrity; no native Qt/engine/hardware acceptance',decision:{file:decisionFile,sha256:sha(decisionFile),quote:decision.quote,date:decision.date},prepared_manifest_sha256:expected,baseline:{file:baselineFile,sha256:sha(baselineFile),artifacts:baseline.artifacts.length},preserved_previous_registry:{file:priorFile,sha256:oldHash},protected:protectedReports,source_artifacts:sources.length,prepared_artifacts:snapshot.artifacts.length,states:data.variants.length,functions:decision.function_ids,selected_baselines:selected,local_links:links,errors};
if (process.argv[2]) {
  const out = guard(root,process.argv[2]), folder = path.resolve('docs/reviews/settings-layers-v1-r02-approval');
  if (!out.startsWith(folder+path.sep)) throw Error('Report must be within approval review directory');
  fs.mkdirSync(path.dirname(out),{recursive:true}); fs.writeFileSync(out,JSON.stringify(report,null,2)+'\n',{flag:'wx'});
}
console.log(JSON.stringify(report,null,2)); process.exitCode = errors.length?1:0;
