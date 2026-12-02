import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import assert from 'node:assert/strict';
import {fileURLToPath} from 'node:url';
import {prepareSnapshot,freezeSnapshot,readRegistry,buildIndex,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';

const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const at=p=>path.join(root,p),read=p=>JSON.parse(fs.readFileSync(at(p),'utf8'));
const put=(p,v)=>{fs.mkdirSync(path.dirname(at(p)),{recursive:true});fs.writeFileSync(at(p),typeof v==='string'?v:JSON.stringify(v,null,2)+'\n',{flag:'wx'});};
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(at(p))).digest('hex').toUpperCase();
const quote='ok,duyệt UI R02 cơ bản nhưng R02 chưa cover hết toàn bộ UI đúng chứ ,tôi thấy còn rất nhiều function tiếp sau chưa có ?';
const date='2026-11-09',out='docs/drafts/tubekit/B01/R02/UI-APPROVAL',decisions=[];
assert(!fs.existsSync(at(out)),'Approval staging already exists; inspect instead of repeating approval');
const choices=[{name:'MAIN',id:'TK-MAIN-001',states:['loaded','selected','add-menu'],pending:['empty'],title:'Main workspace · basic UI layout · R02'},
{name:'PART',id:'TK-PART-001',states:['chooser','diameter','parameters'],pending:['diameter-error','parameter-error'],title:'Circle wizard · basic UI layout · R02'}];
for(const choice of choices){
 const origin='docs/drafts/tubekit/B01/review/'+choice.name+'-R02-P1',s=read(origin+'/REVIEW_SNAPSHOT.json'),full=read(origin+'/REVIEW_DATA.json');
 for(const a of s.artifacts)assert.equal(sha(origin+'/'+a.path),a.sha256.toUpperCase(),'Reviewed package drift');
 const data=structuredClone(full);data.title=choice.title;data.variants=data.variants.filter(v=>choice.states.includes(v.state));assert.equal(data.variants.length,choice.states.length);
 const variants=data.variants.map(v=>v.id),selected=new Set(data.variants.map(v=>v.draft.image));
 const rel=url=>{const idx=url.search(/[?#]/),raw=idx<0?url:url.slice(0,idx),suffix=idx<0?'':url.slice(idx);return path.relative(at(out),path.resolve(at(origin),decodeURIComponent(raw))).replaceAll('\\','/')+suffix;};
 for(const v of data.variants)for(const [group,keys]of [['source',['image','page']],['draft',['image','html']]])for(const key of keys)if(v[group]?.[key])v[group][key]=rel(v[group][key]);
 data.open_items.unshift('User approved basic layout only: '+choice.states.join(', ')+'. Excluded pending layouts: '+choice.pending.join(', ')+'. All functions remain NOT_REVIEWED; OEM semantics/calculations remain unverified.');
 const review=out+'/'+choice.name+'-REVIEW.json';put(review,data);
 const spec=out+'/SPEC-'+choice.name+'.md';
 put(spec,`# ${choice.id} — R02 basic UI layout scope\n\nUser decision ${date}: “${quote}”\n\n## Selected layout only\n\nIncluded states: ${choice.states.join(', ')}. Variant IDs: ${variants.join(', ')}. English en-US, 1366 x 768. This package selects already-reviewed R02-P1 images; it introduces no changed UI pixels, HTML, CSS or JavaScript. Exact source/target image hashes and prototype bytes are checked against the reviewed original package. User approval concerns basic visual layout only.\n\nExcluded/pending layouts: ${choice.pending.join(', ')}; all unseen destination screens, all remaining profile parameter pages and the broader TubeKit UI. Exact empty source is missing; proposed error layouts are kept pending under the conservative interpretation of “UI R02 cơ bản”. Approval does not resolve those gaps.\n\n## Function and implementation status\n\nEvery function contract in FUNCTIONS.json remains NOT_REVIEWED; approved_function_ids is empty. Contracts are included as unapproved context only. No acceptance of validation ranges, edited-value retention, selection gestures, source defaults, numeric keypad adaptation, calculations, CAD solver, files, export, hardware or Qt implementation follows from layout approval. The full live prototype retains unapproved states for traceability; only the variants explicitly listed above are selected layout authority. The approved viewer disables live demo mode.\n\n## Provenance / existing constraints\n\nOrigin package: ${s.baseline_id}, preserved unchanged. ORIGIN-REVIEW_SNAPSHOT.json pins that original review; ORIGIN-SPEC.md is historical context, while this scoped SPEC and BASELINE.json define selected approval. Source dossier and original R02 verification reports remain included. Native popup 511 x 348 and main 1382 x 744 differ from target viewport. Fixed SVG does not compute geometry from numeric inputs. Source metadata paths describe original provenance. CAM/Machine separation, manual user steps, .ltcp primary output and existing ADR-002/003 remain effective.\n`);
 const reserved=new Set(['REVIEW.html','REVIEW_DATA.json','FUNCTIONS.json','SPEC.md']);
 const artifacts=s.artifacts.filter(a=>!reserved.has(a.path)&&(!a.path.startsWith('screens/')||selected.has(a.path)||selected.has(a.path.replace(/\.json$/,'')))).map(a=>({source:origin+'/'+a.path,path:a.path}));
 artifacts.push({source:spec,path:'SPEC.md'},{source:origin+'/SPEC.md',path:'ORIGIN-SPEC.md'},{source:origin+'/REVIEW_SNAPSHOT.json',path:'ORIGIN-REVIEW_SNAPSHOT.json'});
 const baseline_id=choice.id+'-B01-R02-UI1',plan={screen_id:choice.id,baseline_id,name:choice.title,review_data:review,sources:s.sources,artifacts};
 const prepared=prepareSnapshot(root,plan,'docs/drafts/tubekit/B01/review/'+choice.name+'-R02-UI1');
 const snapRel=path.relative(root,prepared.manifest).replaceAll('\\','/'),snap=read(snapRel),newDir=path.dirname(snapRel);
 for(const image of selected)assert.equal(sha(origin+'/'+image),sha(newDir+'/'+image),'Selected reviewed image changed');
 for(const code of ['prototype.html','prototype.css','prototype.js','ribbon.js'])assert.equal(sha(origin+'/'+code),sha(newDir+'/'+code),'Reviewed code changed');
 const decision={actor:'user',date,quote,screen_id:choice.id,baseline_id,layout:true,function_map:false,function_ids:[],scope:'Basic visual layout only for states '+choice.states.join(', ')+'; excludes '+choice.pending.join(', ')+', every function contract and all destination screens not included in these variants.',review_origin:s.baseline_id,approved_variant_ids:variants,pending_layout_states:choice.pending};
 put(out+'/DECISION-'+choice.name+'.json',decision);
 decisions.push({choice,decision,manifest:snapRel,result:freezeSnapshot(root,snapRel,decision,true)});
}
const reg=readRegistry(root);
for(const e of reg.registry.screens){const {choice,decision}=decisions.find(d=>d.choice.id===e.id);assert.equal(e.layout,'APPROVED');assert.equal(e.functions,'NOT_REVIEWED');assert.deepEqual(e.approved_function_ids,[]);e.layout_scope={kind:'basic_visual_layout_only',variant_ids:decision.approved_variant_ids,states:choice.states};e.pending_layout_states=choice.pending;e.draft='drafts/tubekit/B01/review/'+choice.name+'-R02-P1/REVIEW.html';e.draft_review='NOT_REVIEWED';}
fs.writeFileSync(reg.registryFile,reg.text.replace(/<!-- APPROVAL_REGISTRY -->\s*```json\s*[\s\S]*?```/,'<!-- APPROVAL_REGISTRY -->\n```json\n'+JSON.stringify(reg.registry,null,2)+'\n```'));
buildIndex(root);const check=verifyProject(root);assert.equal(check.status,'PASS',JSON.stringify(check));
put('docs/approval-decisions/2026-11-09-tubekit-r02-basic-ui.json',{date,actor:'user',quote,interpretation:'Basic visual subset of previously reviewed R02; conservative exclusion of exact-source-missing empty and proposed errors; no function approval.',decisions:decisions.map(({decision,manifest,result})=>({decision,manifest,result})),verification:check});
console.log(JSON.stringify({status:'RECORDED',selected_layout_states:6,approved_functions:0,verification:check},null,2));
