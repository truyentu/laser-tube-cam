import fs from 'node:fs';
import path from 'node:path';
import {createHash,randomUUID} from 'node:crypto';
import {fileURLToPath} from 'node:url';

const assets=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'../assets');
const registryMarker=/<!-- APPROVAL_REGISTRY -->\s*```json\s*([\s\S]*?)\s*```/g;
const sha=p=>createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const read=p=>JSON.parse(fs.readFileSync(p,'utf8').replace(/^\uFEFF/,''));
const json=x=>JSON.stringify(x,null,2)+'\n';
const slash=p=>p.split(path.sep).join('/');
const esc=x=>String(x??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const inside=(root,p)=>{const r=path.relative(root,p);return r===''||(!r.startsWith('..'+path.sep)&&r!=='..'&&!path.isAbsolute(r))};

export function guard(root,value) {
  if(typeof value!=='string'||!value||value.includes('\0'))throw Error('Invalid local path');
  const p=path.resolve(root,value);if(!inside(root,p))throw Error('Path escapes project: '+value);
  let ancestor=p;while(!fs.existsSync(ancestor)){const parent=path.dirname(ancestor);if(parent===ancestor)break;ancestor=parent;}
  if(fs.existsSync(ancestor)&&!inside(fs.realpathSync(root),fs.realpathSync(ancestor)))throw Error('Symlink path escapes project: '+value);
  return p;
}
function context(project,options={}) {
  const root=fs.realpathSync(path.resolve(project));
  const registry=guard(root,options.registry||'docs/APPROVALS.md');
  const docs=path.dirname(registry);return {root,registryFile:registry,docs,approved:path.join(docs,'approved')};
}
function mutable(c,p) {guard(c.root,p);if(inside(c.approved,p))throw Error('Approved packages are immutable; choose a draft/output path');for(let at=path.dirname(p);;at=path.dirname(at)){if(fs.existsSync(path.join(at,'REVIEW_SNAPSHOT.json')))throw Error('Prepared snapshots are immutable; choose a working draft');if(at===c.root||at===path.dirname(at))break;}return p;}
function write(p,text,exclusive=false){fs.mkdirSync(path.dirname(p),{recursive:true});fs.writeFileSync(p,text,{flag:exclusive?'wx':'w'});}
function packagePath(value){if(typeof value!=='string'||!value||path.isAbsolute(value)||value.includes('\\')||value.split('/').some(p=>p==='..'||p===''||p==='.')||/^[A-Za-z]:/.test(value))throw Error('Package path must be relative and cannot escape: '+value);return value;}
function validId(value){if(!/^[A-Za-z0-9][A-Za-z0-9_-]{0,63}$/.test(value||''))throw Error('Invalid screen/baseline ID: '+value);return value;}
function files(dir){return fs.readdirSync(dir,{withFileTypes:true}).flatMap(e=>{const p=path.join(dir,e.name);if(e.isSymbolicLink())throw Error('Package contains a symlink');return e.isDirectory()?files(p):[p]});}
function localLink(c,base,value) {
  if(typeof value!=='string'||!value||/^[A-Za-z][A-Za-z\d+.-]*:|^\/\//.test(value))throw Error('Expected project-local URL: '+value);
  const at=value.search(/[?#]/),raw=at<0?value:value.slice(0,at),suffix=at<0?'':value.slice(at);
  const target=guard(c.root,path.resolve(base,decodeURIComponent(raw)));if(!fs.existsSync(target)||!fs.statSync(target).isFile())throw Error('Missing local file: '+target);
  return {target,suffix};
}
function relativeUrl(from,target,suffix=''){return slash(path.relative(from,target)).split('/').map(s=>s==='..'?s:encodeURIComponent(s)).join('/')+suffix;}
function mapLinks(data,mapper){const out=structuredClone(data);for(const v of out.variants||[]){for(const [group,keys]of [['source',['image','page']],['draft',['image','html']]])for(const key of keys)if(v[group]?.[key])v[group][key]=mapper(v[group][key]);}return out;}
function validateData(data){
  validId(data.screen_id);if(!Array.isArray(data.variants)||!data.variants.length)throw Error('Review data requires variants');
  const ids=new Set(),funcs=new Set();for(const f of data.functions||[]){validId(f.id);if(funcs.has(f.id))throw Error('Duplicate function ID');funcs.add(f.id);}
  for(const v of data.variants){validId(v.id);if(ids.has(v.id))throw Error('Duplicate variant ID');ids.add(v.id);if(!v.draft?.html&&!v.draft?.image)throw Error('Variant needs actual draft HTML or screenshot');
    if(!v.source?.image&&!v.source?.note)throw Error('Missing source image needs an explicit evidence note');
    for(const h of [...(v.hotspots||[]),...(v.source?.occlusions||[])]){const r=h.rect;if(!Array.isArray(r)||r.length!==4||r.some(n=>typeof n!=='number'||!Number.isFinite(n)||n<0)||r[2]<=0||r[3]<=0||r[0]+r[2]>1.000001||r[1]+r[3]>1.000001)throw Error('Hotspot/mask rectangle must be normalized [x,y,width,height]');if(h.function_id&&!funcs.has(h.function_id))throw Error('Unknown hotspot function ID');}
  }
  const vp=data.viewport||{width:1280,height:800};for(const n of [vp.width,vp.height])if(!Number.isInteger(n)||n<100||n>8192)throw Error('Invalid native viewport');
}
function viewer(data,mode,meta={}) {
  const payload=JSON.stringify({mode,data,meta}).replace(/</g,'\\u003c').replace(/\u2028/g,'\\u2028').replace(/\u2029/g,'\\u2029');
  return fs.readFileSync(path.join(assets,'VIEWER.html'),'utf8')
    .replace('{{VIEWER_CSS}}',fs.readFileSync(path.join(assets,'viewer.css'),'utf8'))
    .replace('{{DATA_JSON}}',payload).replace('{{VIEWER_JS}}',fs.readFileSync(path.join(assets,'viewer.js'),'utf8'));
}
function row(e){return '| '+[e.id,e.name||e.id,e.layout,e.functions,e.baseline_id||'—'].map(x=>String(x).replace(/\|/g,'/')).join(' | ')+' |';}
function registryText(registry,existing){
  const block='<!-- APPROVAL_REGISTRY -->\n```json\n'+json(registry).trimEnd()+'\n```';
  const table='<!-- INSPIRE_TABLE_START -->\n| ID | Screen | UI | Functions | Active baseline |\n| --- | --- | --- | --- | --- |\n'+registry.screens.map(row).join('\n')+'\n<!-- INSPIRE_TABLE_END -->';
  if(!existing)return '# UI approval registry\n\nDesign approval is separate from implementation tests and hardware authorization.\n\n'+table+'\n\n'+block+'\n';
  if(!existing.includes('<!-- INSPIRE_TABLE_START -->'))throw Error('Use the existing project registry tools; native table format is not managed by this helper');
  return existing.replace(/<!-- INSPIRE_TABLE_START -->[\s\S]*?<!-- INSPIRE_TABLE_END -->/,table).replace(registryMarker,block);
}
export function readRegistry(project,options={}) {
  const c=context(project,options),text=fs.readFileSync(c.registryFile,'utf8');
  const matches=[...text.matchAll(registryMarker)];if(matches.length!==1)throw Error('Expected one embedded APPROVAL_REGISTRY block');
  const registry=JSON.parse(matches[0][1]);if(!Array.isArray(registry.screens)||new Set(registry.screens.map(e=>e.id)).size!==registry.screens.length)throw Error('Invalid/duplicate screen registry');
  if(registry.authority!==path.basename(c.registryFile))throw Error('Registry authority mismatch');return {...c,registry,text};
}
export function initProject(project,options={}) {
  const c=context(project,options);fs.mkdirSync(c.docs,{recursive:true});
  if(!fs.existsSync(c.registryFile))write(c.registryFile,registryText({schema_version:1,baseline_format:'inspire-1',authority:path.basename(c.registryFile),approval_is_not_implementation_test:true,screens:[],history:[]}),true);
  const guide=path.join(c.docs,'PROJECT_GUIDE.md');if(!fs.existsSync(guide))write(guide,fs.readFileSync(path.join(assets,'PROJECT_GUIDE.md'),'utf8').replace(/\{\{PROJECT_NAME\}\}/g,path.basename(c.root)).replace(/\{\{APPROVALS_URL\}\}/g,encodeURIComponent(path.basename(c.registryFile))).replace(/\{\{STATUS_URL\}\}/g,'PROJECT_STATUS.md').replace(/\{\{PENDING_INDEX_URL\}\}/g,'drafts/INDEX.html').replace(/\{\{SOURCE_INDEX_URL\}\}/g,'ui-reference/INDEX.md'),true);
  for(const [name,content]of [['PROJECT_STATUS.md','# Current UI design work\n\nNo design approval or product verification is implied by initialization.\n'],['ui-reference/INDEX.md','# Source catalogue\n\nRecord source identity, edition, physical/printed pages, inspected images and unresolved evidence here.\n']]){const p=path.join(c.docs,name);if(!fs.existsSync(p))write(p,content,true);}
  buildIndex(project,options);return {status:'READY',registry:c.registryFile};
}
export function buildReview(project,dataFile,output,options={}) {
  const c=context(project,options),src=guard(c.root,dataFile),out=mutable(c,guard(c.root,output)),data=read(src);validateData(data);
  const rebased=mapLinks(data,value=>{const link=localLink(c,path.dirname(src),value);return relativeUrl(path.dirname(out),link.target,link.suffix)});
  write(out,viewer(rebased,'review',{built_at:new Date().toISOString(),registry:relativeUrl(path.dirname(out),c.registryFile)}));
  if(options.track){const r=readRegistry(project,options);if(r.registry.baseline_format!=='inspire-1')throw Error('Use native project tools to track this draft');const registry=structuredClone(r.registry);let entry=registry.screens.find(e=>e.id===data.screen_id);if(!entry){entry={id:data.screen_id,name:data.title||data.screen_id,layout:'NOT_REVIEWED',functions:'NOT_REVIEWED'};registry.screens.push(entry);}entry.draft=slash(path.relative(c.docs,out));entry.draft_review='NOT_REVIEWED';write(c.registryFile,registryText(registry,r.text));buildIndex(project,options);}return out;
}
function assertHtmlDependencies(directory,artifacts) {
  const allowed=new Set(artifacts.map(a=>path.resolve(directory,a.path)));
  for(const a of artifacts){if(!/\.(html?|css)$/i.test(a.path))continue;const full=path.resolve(directory,a.path),text=fs.readFileSync(full,'utf8');
    const urls=[];if(/\.css$/i.test(a.path)){for(const m of text.matchAll(/url\(\s*["']?([^\s"')]+)["']?\s*\)/g))urls.push(m[1]);}
    else for(const tag of text.matchAll(/<(?:img|script|link|iframe|source|video|audio)\b[^>]*>/gi))for(const m of tag[0].matchAll(/(?:src|href|poster)\s*=\s*["']([^"']+)["']/gi))urls.push(m[1]);
    for(const url of urls){if(url.startsWith('#')||url.startsWith('data:'))continue;if(/^[A-Za-z][A-Za-z\d+.-]*:|^\/\//.test(url))throw Error('Active remote dependency in snapshot HTML/CSS');const target=path.resolve(path.dirname(full),decodeURIComponent(url.split(/[?#]/)[0]));if(!inside(directory,target)||!allowed.has(target))throw Error('Unlisted/relocated HTML dependency: '+url+' in '+a.path);}
  }
}
export function prepareSnapshot(project,plan,output,options={}) {
  const c=context(project,options);validId(plan.screen_id);validId(plan.baseline_id);
  const out=mutable(c,guard(c.root,output));if(fs.existsSync(out))throw Error('Snapshot directory already exists');
  const sourceData=guard(c.root,plan.review_data),data=read(sourceData);validateData(data);if(data.screen_id!==plan.screen_id)throw Error('Snapshot screen mismatch');
  const reserved=new Set(['BASELINE.json','REVIEW_SNAPSHOT.json','REVIEW_DATA.json','FUNCTIONS.json','REVIEW.html']);
  const entries=(plan.artifacts||[]).map(a=>({source:guard(c.root,a.source),path:packagePath(a.path)}));
  if(!entries.some(a=>a.path==='SPEC.md'))throw Error('Snapshot requires SPEC.md');
  if(new Set(entries.map(a=>a.path.toLowerCase())).size!==entries.length||entries.some(a=>reserved.has(a.path)))throw Error('Duplicate/reserved artifact path');
  const mappings=new Map(entries.map(a=>[a.source,a.path]));
  const packaged=mapLinks(data,value=>{const link=localLink(c,path.dirname(sourceData),value),mapped=mappings.get(link.target);if(!mapped)throw Error('Review reference is not listed as a snapshot artifact: '+value);return slash(mapped)+link.suffix});
  const sources=(plan.sources||[]).map(s=>{const p=guard(c.docs,s.path);const digest=sha(p);if(s.sha256&&s.sha256.toUpperCase()!==digest)throw Error('Pinned source hash changed');return {...s,path:slash(path.relative(c.docs,p)),sha256:digest}});
  for(const a of entries){if(!fs.statSync(a.source).isFile())throw Error('Artifact source is not a file');}
  // All data/path checks above happen before creating the new snapshot directory.
  fs.mkdirSync(out,{recursive:true});for(const a of entries){const to=path.join(out,a.path);fs.mkdirSync(path.dirname(to),{recursive:true});fs.copyFileSync(a.source,to,fs.constants.COPYFILE_EXCL);}
  assertHtmlDependencies(out,entries);
  write(path.join(out,'FUNCTIONS.json'),json({functions:packaged.functions||[]}),true);
  write(path.join(out,'REVIEW_DATA.json'),json(packaged),true);
  write(path.join(out,'REVIEW.html'),viewer(packaged,'review',{snapshot:true,baseline_id:plan.baseline_id}),true);
  const artifacts=files(out).map(p=>({path:slash(path.relative(out,p)),sha256:sha(p)}));
  const snapshot={schema_version:1,screen_id:plan.screen_id,baseline_id:plan.baseline_id,name:plan.name||data.title||plan.screen_id,created_at:new Date().toISOString(),approval:'NOT_REVIEWED',review_data:'REVIEW_DATA.json',functions:packaged.functions||[],sources,artifacts};
  const manifest=path.join(out,'REVIEW_SNAPSHOT.json');write(manifest,json(snapshot),true);return {status:'PREPARED',directory:out,manifest,review:path.join(out,'REVIEW.html')};
}
function checkFiles(directory,artifacts,errors){
  const seen=new Set();for(const a of artifacts||[]){try{packagePath(a.path);if(seen.has(a.path.toLowerCase()))throw Error('Duplicate artifact');seen.add(a.path.toLowerCase());const p=guard(directory,a.path);if(sha(p)!==String(a.sha256).toUpperCase())throw Error('Artifact hash changed: '+a.path);}catch(e){errors.push(e.message);}}
}
function same(a,b){return JSON.stringify(a)===JSON.stringify(b);}
export function freezeSnapshot(project,snapshotFile,decision,confirmed=false,options={}) {
  if(!confirmed)throw Error('Explicit user approval confirmation is required');
  const c=readRegistry(project,options);if(c.registry.baseline_format!=='inspire-1')throw Error('Use this project\'s native approval tools; its baseline format is not inspire-1');
  const source=guard(c.root,snapshotFile),s=read(source),dir=path.dirname(source);validId(s.screen_id);validId(s.baseline_id);
  if(decision.actor!=='user'||!decision.quote?.trim()||!decision.scope?.trim()||!/^\d{4}-\d{2}-\d{2}$/.test(decision.date||''))throw Error('Approval needs user decision quote, scope and date');
  if(decision.screen_id!==s.screen_id||decision.baseline_id!==s.baseline_id)throw Error('Approval screen/baseline mismatch');
  const errors=[];checkFiles(dir,s.artifacts,errors);const actual=files(dir).map(p=>slash(path.relative(dir,p))).filter(p=>p!=='REVIEW_SNAPSHOT.json');
  if(actual.length!==s.artifacts.length||actual.some(p=>!s.artifacts.some(a=>a.path===p)))errors.push('Snapshot file inventory changed');
  if(errors.length)throw Error('Snapshot drift: '+errors.join('; '));
  const functions=read(path.join(dir,'FUNCTIONS.json')).functions;if(!same(functions,s.functions))throw Error('Function inventory changed');
  const known=functions.map(f=>f.id);let approved=decision.function_map===true?[...known]:[...(decision.function_ids||[])];
  if(new Set(approved).size!==approved.length||approved.some(id=>!known.includes(id)))throw Error('Unknown/duplicate function in approval inventory');
  if(decision.function_map===true&&!known.length)throw Error('Cannot approve an empty function map');
  let layout=decision.layout===true;const inherited=[];
  if(layout&&read(path.join(dir,s.review_data)).variants.some(v=>!v.draft?.image))throw Error('Layout approval requires a captured screenshot for every included variant; prepare a smaller snapshot for a narrower scope');
  const previous=c.registry.screens.find(e=>e.id===s.screen_id);
  if(previous?.baseline){
    const integrity=verifyProject(project,options);if(integrity.status!=='PASS')throw Error('Existing baseline integrity failure: '+integrity.errors.join('; '));
    const old=read(guard(c.docs,previous.baseline));
    for(const id of previous.approved_function_ids||((previous.functions==='APPROVED')?(old.functions||[]).map(f=>f.id):[])){
      if(approved.includes(id))continue;const before=(old.functions||[]).find(f=>f.id===id),after=functions.find(f=>f.id===id);
      if(!same(before,after))throw Error('Changed previously approved function needs an explicit decision: '+id);approved.push(id);inherited.push(id);
    }
    if(previous.layout==='APPROVED'&&!layout){
      const oldData=old.review_data?read(path.join(path.dirname(guard(c.docs,previous.baseline)),old.review_data)):null;
      const nowData=read(path.join(dir,s.review_data));
      const signature=(data,base)=>JSON.stringify({viewport:data?.viewport,images:(data?.variants||[]).map(v=>({id:v.id,sha:v.draft?.image?sha(guard(base,v.draft.image)):null}))});
      if(!oldData||signature(oldData,path.dirname(guard(c.docs,previous.baseline)))!==signature(nowData,dir))throw Error('Changed previously approved layout needs an explicit decision');layout=true;
    }
  }
  if(!layout&&!approved.length)throw Error('Decision does not approve any reviewed scope');
  const destination=guard(c.root,path.join(c.approved,s.screen_id,s.baseline_id.replace(s.screen_id+'-','')));
  if(fs.existsSync(destination))throw Error('Approved baseline already exists; it cannot be overwritten');
  for(const p of s.sources||[])if(sha(guard(c.docs,p.path))!==p.sha256.toUpperCase())throw Error('Pinned source hash changed before freeze');
  const functionStatus=approved.length===known.length&&known.length?'APPROVED':approved.length?'PARTIALLY_APPROVED':'NOT_REVIEWED';
  const baseline={schema_version:1,format:'inspire-1',screen_id:s.screen_id,baseline_id:s.baseline_id,name:s.name,date:decision.date,
    approval:{layout:layout?'APPROVED':'NOT_REVIEWED',function_map:functionStatus,decision:decision.quote,scope:decision.scope,actor:'user',destination_screen_layouts_approved:false,inherited_function_ids:inherited},
    implementation_verified:false,review_data:s.review_data,functions,approved_function_ids:known.filter(id=>approved.includes(id)),unreviewed_function_ids:known.filter(id=>!approved.includes(id)),sources:s.sources,
    artifacts:[...s.artifacts,{path:'REVIEW_SNAPSHOT.json',sha256:sha(source)}]};
  const manifestText=json(baseline),manifestHash=createHash('sha256').update(manifestText).digest('hex').toUpperCase();
  const entry={id:s.screen_id,name:s.name,layout:baseline.approval.layout,functions:functionStatus,baseline_id:s.baseline_id,baseline:slash(path.relative(c.docs,path.join(destination,'BASELINE.json'))),manifest_sha256:manifestHash,approved_function_ids:baseline.approved_function_ids,unreviewed_function_ids:baseline.unreviewed_function_ids,draft:slash(path.relative(c.docs,path.join(dir,'REVIEW.html'))),draft_review:layout&&functionStatus==='APPROVED'?'APPROVED':'NOT_REVIEWED'};
  const registry=structuredClone(c.registry);registry.updated=decision.date;registry.screens=registry.screens.filter(e=>e.id!==s.screen_id);registry.screens.push(entry);registry.history||=[];registry.history.push({screen:s.screen_id,baseline_id:s.baseline_id,date:decision.date,quote:decision.quote,scope:decision.scope});
  const updated=registryText(registry,c.text);if(fs.readFileSync(c.registryFile,'utf8')!==c.text)throw Error('Registry changed during approval; retry after rereading it');
  fs.mkdirSync(destination,{recursive:true});for(const a of baseline.artifacts){const to=path.join(destination,a.path);fs.mkdirSync(path.dirname(to),{recursive:true});fs.copyFileSync(path.join(dir,a.path),to,fs.constants.COPYFILE_EXCL);}write(path.join(destination,'BASELINE.json'),manifestText,true);
  // Preserve the old registry as history. If registry publication fails, the new package is not active.
  write(path.join(c.docs,'approval-history',new Date().toISOString().replace(/[:.]/g,'-')+'-'+randomUUID()+'.md'),c.text,true);
  const temp=c.registryFile+'.'+randomUUID()+'.tmp';write(temp,updated,true);fs.renameSync(temp,c.registryFile);
  buildIndex(project,options);return {status:'FROZEN',baseline_id:s.baseline_id,directory:destination,registry:c.registryFile};
}
export function verifyProject(project,options={}) {
  let c;try{c=readRegistry(project,options)}catch(e){return {status:'FAIL',errors:[e.message],checked:[]}}const errors=[],checked=[];
  for(const e of c.registry.screens){
    if(!e.baseline){if(e.layout==='APPROVED'||e.functions==='APPROVED')errors.push('Approved scope has no baseline: '+e.id);continue;}
    try{const file=guard(c.docs,e.baseline);if(sha(file)!==String(e.manifest_sha256).toUpperCase())throw Error('Pinned manifest hash changed: '+e.id);const m=read(file),dir=path.dirname(file);
      if(m.screen_id!==e.id||m.baseline_id!==e.baseline_id||m.approval.layout!==e.layout||m.approval.function_map!==e.functions)throw Error('Registry/manifest scope mismatch: '+e.id);
      checkFiles(dir,m.artifacts,errors);for(const s of m.sources||[])if(sha(guard(c.docs,s.path))!==s.sha256.toUpperCase())errors.push('Pinned source changed: '+s.path);
      if(m.format==='inspire-1'){const f=read(path.join(dir,'FUNCTIONS.json')).functions;if(!same(f,m.functions))errors.push('Function map mismatch');const d=read(path.join(dir,m.review_data));if(!same(d.functions||[],f))errors.push('Review/function inventory mismatch');if(!same(m.approved_function_ids,e.approved_function_ids)||!same(m.unreviewed_function_ids,e.unreviewed_function_ids))errors.push('Function approval scope mismatch');}
      checked.push({screen:e.id,baseline:e.baseline_id,artifacts:m.artifacts.length});
    }catch(err){errors.push(err.message)}
  }
  if(c.text.includes('<!-- INSPIRE_TABLE_START -->'))for(const e of c.registry.screens)if(!c.text.includes(row(e)))errors.push('Visible table disagrees with registry: '+e.id);
  return {status:errors.length?'FAIL':'PASS',errors,checked};
}
export function buildApproved(project,screenId,output,options={}) {
  const check=verifyProject(project,options);if(check.status!=='PASS')throw Error('Approved integrity verification failed: '+check.errors.join('; '));
  const c=readRegistry(project,options),e=c.registry.screens.find(e=>e.id===screenId);if(!e?.baseline)throw Error('No active approved package for '+screenId);
  const manifest=guard(c.docs,e.baseline),m=read(manifest),dir=path.dirname(manifest),out=mutable(c,guard(c.root,output));
  let data;if(m.review_data)data=read(guard(dir,m.review_data));else{const images=m.artifacts.filter(a=>/\.(png|jpe?g)$/i.test(a.path));data={screen_id:e.id,title:e.name||e.id,variants:images.map((a,i)=>({id:'artifact-'+i,state:a.path,source:{note:'See the pinned sources and SPEC for this existing project package.'},draft:{image:a.path}})),functions:m.functions||[],data:[],navigation:[],open_items:[]};if(!data.variants.length)data.variants=[{id:'spec',state:'spec',source:{note:'This approved scope has no standalone UI image.'},draft:{},note:'Read the approved specification.'}];}
  const rebased=mapLinks(data,value=>{const l=localLink(c,dir,value);return relativeUrl(path.dirname(out),l.target,l.suffix)});
  for(const [file,key]of [['DATA_SOURCES.md','data_text'],['CHILDREN.json','navigation_text']])if(fs.existsSync(path.join(dir,file)))rebased[key]=fs.readFileSync(path.join(dir,file),'utf8');
  rebased.functions=m.functions||[];write(out,viewer(rebased,'approved',{baseline_id:e.baseline_id,layout:e.layout,functions:e.functions,scope:m.approval.scope||m.approval.decision,approved_function_ids:m.approved_function_ids||[],unreviewed_function_ids:m.unreviewed_function_ids||[],implementation_verified:m.implementation_verified===true,registry:relativeUrl(path.dirname(out),c.registryFile),spec:relativeUrl(path.dirname(out),path.join(dir,'SPEC.md')),built_at:new Date().toISOString()}));return out;
}
export function buildIndex(project,options={}) {
  const c=readRegistry(project,options),pending=[],approved=[];
  const index=path.join(c.docs,'drafts/INDEX.html');for(const e of c.registry.screens){const item='<li><b>'+esc(e.id)+'</b> · '+esc(e.name||e.id)+' · UI '+esc(e.layout)+' / Functions '+esc(e.functions);
    if(e.layout!=='APPROVED'||e.functions!=='APPROVED'||e.draft_review==='NOT_REVIEWED'){const link=e.draft?' · <a href="'+esc(relativeUrl(path.dirname(index),guard(c.docs,e.draft)))+'">Review draft</a>':'';pending.push(item+link+(e.draft_review==='NOT_REVIEWED'?' · draft NOT_REVIEWED':'')+'</li>');}if(e.baseline){const out=path.join(c.docs,'approved-view',e.id+'.html');buildApproved(project,e.id,out,options);approved.push(item+' · <a href="'+esc(relativeUrl(path.dirname(index),out))+'">'+esc(e.baseline_id)+'</a></li>');}}
  write(index,'<!doctype html><html lang="vi"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>UI review index</title><style>body{font:16px/1.6 system-ui;max-width:1100px;margin:32px auto;padding:0 20px}li{margin:14px 0}a{color:#086b7b}</style><h1>UI review</h1><p>Selected by <a href="'+esc(relativeUrl(path.dirname(index),c.registryFile))+'">approval registry</a>. Design approval is separate from product tests.</p><h2>Pending scopes</h2><ul>'+pending.join('')+'</ul><h2>Active approved packages</h2><ul>'+approved.join('')+'</ul><p>Draft directory membership does not determine approval.</p></html>');return index;
}
