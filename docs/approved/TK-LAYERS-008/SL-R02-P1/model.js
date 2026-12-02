/* In-tab review fixture only. No engine, file I/O or machine connection. */
(()=>{
'use strict';
const clone=x=>structuredClone(x);
const colors=['#00FF00','#FFFF00','#0000FF','#8383FF','#00FFFF','#FF00FF','#FF0000','#FF7F38'];
const id=n=>'layer-'+String(n).padStart(2,'0');
const fail=(message,field)=>{const e=new Error(message);e.field=field;throw e;};
function catalogue(){return colors.map((color,i)=>({id:id(i+1),slot:i+1,name:i===0?'Default Cut':i===7?'Mark / Engrave':'Layer '+(i+1),color,intent:i===7?'engrave':'cut',role:i===0?'default-cut':i===7?'default-mark':'regular',visible:true,suggested:{feedrate:null,power:null,pierceTime:null}}));}
function fixture(empty=false){
 const contours=(partId,items)=>items.map(([cid,kind,layer])=>({id:cid,partId,epoch:1,kind,layerId:id(layer)}));
 return {generation:1,contentRevision:0,savedRevision:0,layers:catalogue(),parts:empty?[]:[
  {id:'pA',name:'Circle D100 · t2 · L100',epoch:1,craftRevision:0,demand:3,checked:true,contours:contours('pA',[['c1','cutoff',1],['c2','hole',2],['c3','mark',8]])},
  {id:'pB',name:'Tube D60 · t2 · L150',epoch:1,craftRevision:0,demand:2,checked:false,contours:contours('pB',[['c1','cutoff',2],['c2','hole',2]])}],
  results:empty?[]:[{id:'rA',name:'Circle D100 · Nest 1',partIds:['pA'],locked:true,order:['c1','c2','c3'],stale:[],checked:false,placements:1,repeats:1},{id:'rB',name:'Circle D100 · Nest 2',partIds:['pA'],locked:false,order:['c1','c2','c3'],stale:[],checked:false,placements:2,repeats:1},{id:'rC',name:'Tube D60 · Nest 1',partIds:['pB'],locked:false,order:['c1','c2'],stale:[],checked:false,placements:2,repeats:1}],
  context:empty?'empty':'part',partId:empty?null:'pA',resultId:'rA',selected:empty?[]:['c1'],activeViewLayerId:id(1),busy:false,autoOperations:0};
}
const part=s=>s.parts.find(p=>p.id===s.partId);
const token=s=>JSON.stringify([s.generation,s.contentRevision,s.context,s.partId,part(s)?.epoch,[...s.selected].sort()]);
function check(s,d){if(s.busy)fail('Workspace is busy — wait until stopped');if(token(s)!==d.token)fail('Context changed — reopen this dialog');}
function number(raw,key){
 if(raw===null||raw===undefined||raw==='')return null;
 const text=String(raw).trim();if(!text)return null;
 if(!/^[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:e[+-]?\d+)?$/i.test(text))fail('Enter a complete en-US number',key);
 const v=Number(text);if(!Number.isFinite(v)||v<0||(key!=='pierceTime'&&v===0))fail(key==='pierceTime'?'Pierce time must be at least 0 ms':'Value must be greater than 0',key);return v;
}
function normalized(layers){
 if(!Array.isArray(layers)||layers.length!==8)fail('Project requires exactly 8 layers');
 return layers.map((l,i)=>{
  if(l.id!==id(i+1)||l.slot!==i+1||l.role!==(i===0?'default-cut':i===7?'default-mark':'regular'))fail('Layer identity or protected role is invalid','intent');
  if(!['cut','engrave'].includes(l.intent)||(i===0&&l.intent!=='cut')||(i===7&&l.intent!=='engrave'))fail('Protected or invalid layer intent','intent');
  if(typeof l.name!=='string'||/[\p{Cc}]/u.test(l.name)||[...l.name.trim()].length<1||[...l.name.trim()].length>40)fail('Name requires 1–40 characters and no control characters','name');
  if(typeof l.color!=='string'||!/^#[\da-f]{6}$/i.test(l.color))fail('Color requires #RRGGBB','color');
  const out={...clone(l),name:l.name.trim(),color:l.color.toUpperCase(),suggested:{}};
  for(const key of ['feedrate','power','pierceTime'])out.suggested[key]=number(l.suggested?.[key],key);
  if(l.intent==='engrave'&&out.suggested.pierceTime!==null)fail('Engrave has no pierce time','pierceTime');
  return out;
 });
}
function editor(s){return {token:token(s),layers:clone(s.layers),notice:''};}
function setIntent(d,layerId,intent){const l=d.layers.find(l=>l.id===layerId);if(!l)fail('Unknown layer');if(l.intent===intent)return;if(l.role!=='regular')fail('This layer has a protected intent','intent');l.intent=intent;l.suggested={feedrate:null,power:null,pierceTime:null};d.notice='Intent changed: all staged suggestions for this layer were cleared.';}
function changes(s,layers){return layers.map((l,i)=>({l,old:s.layers[i],meta:l.name!==s.layers[i].name||l.color!==s.layers[i].color,intent:l.intent!==s.layers[i].intent,suggestions:JSON.stringify(l.suggested)!==JSON.stringify(s.layers[i].suggested)})).filter(x=>x.meta||x.intent||x.suggestions);}
function affected(s,edits){const ids=new Set();for(const p of s.parts)if(p.contours.some(c=>edits.some(e=>(e.intent||e.suggestions)&&e.l.id===c.layerId)))ids.add(p.id);const rows=s.results.filter(r=>r.partIds.some(pid=>ids.has(pid)));return {ids,rows};}
function editorPreview(s,d){const layers=normalized(d.layers),edits=changes(s,layers),a=affected(s,edits);return {changed:edits.length,parts:a.ids.size,results:a.rows.length,locked:a.rows.filter(r=>r.locked).length,edits};}
function stale(s,partReasons){for(const p of s.parts)if(partReasons.has(p.id))p.craftRevision++;for(const r of s.results){const reasons=r.partIds.flatMap(pid=>[...(partReasons.get(pid)||[])]);r.stale=[...new Set([...r.stale,...reasons])];}}
function applyEditor(s,d){
 check(s,d);const layers=normalized(d.layers),edits=changes(s,layers);if(!edits.length)return {changed:0};
 const reasons=new Map();for(const p of s.parts){const set=new Set();for(const e of edits)if(p.contours.some(c=>c.layerId===e.l.id)){if(e.intent)set.add('LayerIntentChanged');if(e.suggestions)set.add('LayerSuggestionsChanged');}if(set.size)reasons.set(p.id,set);}
 s.layers=layers;s.contentRevision++;stale(s,reasons);return {changed:edits.length,affectedParts:reasons.size};
}
function assignment(s){
 if(s.context!=='part'||!part(s)||!part(s).contours.length)fail('Activate a source part to assign layers');
 if(s.busy)fail('Workspace is busy — wait until stopped');
 return {token:token(s),partId:s.partId,epoch:part(s).epoch,refs:s.selected.map(cid=>({partId:s.partId,epoch:part(s).epoch,id:cid})),scope:'selected',filter:'all',target:id(1)};
}
function assignPreview(s,d){
 check(s,d);const p=part(s);if(!p||s.context!=='part'||p.id!==d.partId||p.epoch!==d.epoch)fail('Context changed — reopen this dialog');
 if(!s.layers.some(l=>l.id===d.target))fail('Unknown target LayerId');
 if(!['selected','all'].includes(d.scope)||!['all','cutoff','hole','mark'].includes(d.filter))fail('Invalid assignment scope/filter');
 for(const r of d.refs)if(r.partId!==p.id||r.epoch!==p.epoch||!p.contours.some(c=>c.id===r.id&&c.partId===p.id&&c.epoch===p.epoch))fail('Invalid contour reference — request rejected');
 const refs=p.contours.filter(c=>(d.scope==='all'||d.refs.some(r=>r.id===c.id))&&(d.filter==='all'||c.kind===d.filter));
 if(refs.some(c=>c.partId!==p.id||c.epoch!==p.epoch||!s.layers.some(l=>l.id===c.layerId)))fail('Invalid active contour binding');
 const prior=[...new Set(refs.map(c=>c.layerId))],rows=s.results.filter(r=>r.partIds.includes(p.id));
 return {refs,matched:refs.length,changed:refs.filter(c=>c.layerId!==d.target).length,before:prior.length>1?'Mixed':prior.length?('L'+Number(prior[0].slice(-2))):'None',parts:refs.length?1:0,results:rows.length,locked:rows.filter(r=>r.locked).length};
}
function applyAssign(s,d){const p=assignPreview(s,d);if(!p.changed)return {changed:0,matched:p.matched};for(const c of p.refs)c.layerId=d.target;s.contentRevision++;stale(s,new Map([[d.partId,new Set(['LayerAssignmentChanged'])]]));return {changed:p.changed,matched:p.matched,target:d.target};}
function view(s,lid){if(s.busy)fail('Workspace is busy — wait until stopped');if(!s.layers.some(l=>l.id===lid))fail('Unknown layer');s.activeViewLayerId=lid;}
function readiness(l){
 const names={feedrate:'Feedrate',power:'Power',pierceTime:'Pierce time'},required=l.intent==='engrave'?['feedrate','power']:['feedrate','power','pierceTime'];
 const missing=required.filter(k=>l.suggested[k]===null||l.suggested[k]==='');
 return missing.length?'Preview unavailable · Not set: '+missing.map(k=>names[k]).join(', '):'Preview unavailable · real engine capability not verified';
}
function create(s){if(s.busy)fail('Workspace is busy');const n=s.parts.length+1,pid='p'+n;s.parts.push({id:pid,name:'Circle D100 · new '+n,epoch:1,craftRevision:0,demand:1,checked:false,contours:[{id:'c1',partId:pid,epoch:1,kind:'cutoff',layerId:id(1)}]});s.contentRevision++;s.context='part';s.partId=pid;s.selected=[];return pid;}
function importPreview(s,o){
 if(o.mixed)fail('MixedSegmentMappingUnsupported — import cannot commit');
 if(o.mapping&&!s.layers.some(l=>l.id===o.mapping))fail('Unknown target LayerId — import rejected');
 if(o.recognize&&!o.capability)fail('Reader marking/layer capability unavailable');
 if(o.recognize&&o.source==='unknown'&&!o.ack)fail('Acknowledge default mapping before importing');
 return !o.recognize?id(1):o.mapping||(o.source==='mark'?id(8):id(1));
}
function importPart(s,o){if(s.busy)fail('Workspace is busy');const lid=importPreview(s,o);const pid=create(s),p=part(s);p.name='Imported sample · '+pid;p.contours[0].layerId=lid;p.contours[0].kind=o.source==='mark'?'mark':'cutoff';return pid;}
function guardStage(s,op,rid=s.resultId){const rows=op==='Nest'?s.results.filter(r=>r.locked):s.results.filter(r=>r.id===rid);if(rows.some(r=>r.stale.length))return op+' unavailable — stale '+(op==='Nest'?'locked result must be resolved':'result must be rebuilt');return op+' unavailable — review fixture; no engine or file writer';}
function validateProject(s){
 s.layers=normalized(s.layers);const pids=new Set();for(const p of s.parts){if(pids.has(p.id))fail('Duplicate PartId');pids.add(p.id);const cids=new Set();for(const c of p.contours){if(cids.has(c.id)||c.partId!==p.id||c.epoch!==p.epoch||!s.layers.some(l=>l.id===c.layerId))fail('Dangling contour/layer/epoch binding');cids.add(c.id);}}
 for(const r of s.results)if(r.partIds.some(pid=>!pids.has(pid)))fail('Dangling result part');
}
function snapshot(s){return clone(s);}
function restore(s,shot){const next=clone(shot);validateProject(next);next.generation=s.generation+1;next.selected=[];next.activeViewLayerId=id(1);next.busy=false;next.parts.forEach(p=>p.checked=false);next.results.forEach(r=>r.checked=false);Object.assign(s,next);}
function newDocument(s){const next=fixture(true);next.generation=s.generation+1;Object.assign(s,next);}
function save(s){s.savedRevision=s.contentRevision;}
globalThis.SLModel={clone,fixture,part,editor,setIntent,editorPreview,applyEditor,assignment,assignPreview,applyAssign,view,readiness,create,importPreview,importPart,guardStage,snapshot,restore,newDocument,save,normalized};
})();
