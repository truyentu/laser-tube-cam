/* Plan28 target illustration. Local fixture state; no CAD/CAM engine, disk or machine. */
(()=>{
'use strict';
const $=id=>document.getElementById(id), clone=x=>structuredClone(x);
const colors=['#00ff00','#ffff00','#0000ff','#8383ff','#00ffff','#ff00ff','#ff0000','#ff7f38'];
const params=new URLSearchParams(location.search), stateId=params.get('fixture')||'start';
const fixtureByState={raw:'F01',start:'F01','starts-off':'F01','lead-line':'F02-B','lead-arc':'F02-B',comp:'F02-B','micro-count':'F01','micro-interval':'F01',layers:'F02-B',stale:'F02-B',result:'F05',rectangle:'F03',transformed:'F04',workspace:'F05',error:'F02-B','error-dismissed':'F02-B',empty:'F01','display-menu':'F02-B'};
let s={fixture:fixtureByState[stateId]||'F01',context:stateId==='result'?'result':stateId==='empty'?'empty':'part',
 contentRevision:stateId==='raw'||stateId==='empty'?0:1,craftRevision:stateId==='raw'||stateId==='empty'?0:1,savedRevision:0,generation:1,
 valid:!['raw','stale','empty','result'].includes(stateId),selected:stateId==='layers'?['c1']:[],activeLayer:1,
 showStarts:stateId!=='starts-off',showSerial:true,showBody:true,showAxes:true,
 start:['start','starts-off'].includes(stateId)?Math.PI/2:0,
 lead:stateId==='lead-arc'?'arc':stateId==='lead-line'?'line':'none',offset:stateId==='comp'?1:0,
 micro:stateId==='micro-count'?5:stateId==='micro-interval'?15:0,
 reason:stateId==='stale'?'CAM paths unavailable — inputs changed. Apply Craft to update.':stateId==='raw'?'CAM paths unavailable — no current cache. Source boundaries only.':'',
 resultStale:stateId==='stale',autoOperations:0};
const fixtureRevisions={raw:[1,0],start:[2,1],'starts-off':[2,1],'lead-line':[2,1],'lead-arc':[2,1],comp:[2,1],'micro-count':[2,1],'micro-interval':[2,1],layers:[1,0],stale:[2,1],error:[1,0],'error-dismissed':[1,0],rectangle:[0,0],transformed:[1,0],workspace:[6,0],result:[6,0],empty:[0,0],'display-menu':[1,0]};
[s.contentRevision,s.craftRevision]=fixtureRevisions[stateId]||[1,0];
let draft=null, errorOpen=stateId==='error';
function contours(){
 const result=[{id:'c1',kind:'cutoff',layer:1,end:0},{id:'c2',kind:'cutoff',layer:1,end:200}];
 if(s.fixture==='F05')result[1].end=100;
 if(s.fixture==='F02-B')return [{id:'c1',kind:'hole',layer:stateId==='stale'?1:2},{id:'c2',kind:'mark',layer:stateId==='stale'?1:8}];
 if(s.fixture==='F04')return [{id:'c1',kind:'analytic-loop',layer:2},{id:'c2',kind:'analytic-circle',layer:2}];
 return result;
}
function profile(){return s.fixture==='F05'?{r:50,L:100,name:'Circle D100',spec:'Circle D100 · t2 · L100'}:s.fixture==='F03'?{r:25,L:200,name:'Rectangle 60 × 40',spec:'Rectangle 60 × 40 · t2 · L200'}:{r:25,L:200,name:s.fixture==='F04'?'g4-line-arc-circle':s.fixture==='F02-B'?'cv-hole-mark':'Circle D50',spec:'Circle D50 · t2 · L200'};}
function chart(c,t,raw=false){
 const p=profile(),off=!raw&&s.valid?s.offset:0,angle=t*Math.PI*2+(raw?0:s.start);
 if(c.kind==='analytic-circle')return [60+4*Math.cos(t*2*Math.PI),30+4*Math.sin(t*2*Math.PI)];
 if(c.kind==='analytic-loop'){
  if(t<=1/3){const a=t*3*Math.PI/2;return [20+5*Math.cos(a),30+5*Math.sin(a)];}
  if(t<=2/3)return [20,35-(t-1/3)*15];
  return [20+(t-2/3)*15,30];
 }
 if(c.kind==='hole')return [100+(10-off)*Math.cos(t*2*Math.PI),(p.r*Math.PI/2)+(10-off)*Math.sin(t*2*Math.PI)];
 if(c.kind==='mark')return [82+36*t,p.r*Math.PI/2+8];
 return [c.end+(c.end===0?-off:off),angle*p.r];
}
function world(q){
 const p=profile();
 if(s.fixture==='F03'){
  const distance=((q[1]/(2*Math.PI*p.r)*200)%200+200)%200;
  let y,z;
  if(distance<60){y=-30+distance;z=20;}else if(distance<100){y=30;z=20-(distance-60);}else if(distance<160){y=30-(distance-100);z=-20;}else{y=-30;z=-20+(distance-160);}
  return [q[0],y,z];
 }
 return [q[0],p.r*Math.cos(q[1]/p.r),p.r*Math.sin(q[1]/p.r)];
}
function project(q){
 let [x,y,z]=world(q);
 // F04 illustrates one rigid source transform, applied once before projection.
 if(s.fixture==='F04'){const a=Math.PI/9;[y,z]=[y*Math.cos(a)-z*Math.sin(a),y*Math.sin(a)+z*Math.cos(a)];x+=5;}
 
 const v=s.camera||'full';
 if(v==='front')return [500+4*y,250-4*z];
 if(v==='rear')return [500-4*y,250-4*z];
 if(v==='left')return [250+2.4*x,250-3*z];
 if(v==='right')return [730-2.4*x,250-3*z];
 if(v==='top')return [250+2.4*x,250+3*y];
 if(v==='bottom')return [250+2.4*x,250-3*y];
 return [230+2.4*x+.8*y,320-.8*x+.5*y-1.7*z];
}
const xy=p=>p.map(n=>n.toFixed(2)).join(' ');
function path(c,a=0,b=1,raw=false){const n=Math.max(2,Math.ceil((b-a)*240));return Array.from({length:n+1},(_,i)=>(i?'L':'M')+xy(project(chart(c,a+(b-a)*i/n,raw)))).join(' ');}
function svgPath(d,css,extra=''){return `<path class="${css}" d="${d}" ${extra}/>`;}
function silhouette(cs){
 const solidEnds=[{id:'solid-start',kind:'cutoff',end:0},{id:'solid-end',kind:'cutoff',end:profile().L}];
 const points=solidEnds.flatMap(c=>Array.from({length:241},(_,i)=>project(chart(c,i/240,true)))).sort((a,b)=>a[0]-b[0]||a[1]-b[1]);
 const cross=(a,b,c)=>(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
 const half=pts=>{const h=[];for(const p of pts){while(h.length>1&&cross(h.at(-2),h.at(-1),p)<=0)h.pop();h.push(p);}return h;};
 const lo=half(points),hi=half([...points].reverse());lo.pop();hi.pop();return lo.concat(hi).map((p,i)=>(i?'L':'M')+xy(p)).join(' ')+' Z';
}
function geometry(){
 if(s.context==='empty')return '';
 const cs=contours(),p=profile(),can=s.context==='part'&&s.valid;
 let out='<defs><linearGradient id="cv-body" x1="0" y1="0" x2="1" y2="1"><stop stop-color="#9f80db"/><stop offset=".5" stop-color="#6e51af"/><stop offset="1" stop-color="#ba99f5"/></linearGradient></defs>';
 if(s.showBody)out+=svgPath(silhouette(cs),'cv-solid');
 for(const [i,c] of cs.entries()){
  const picked=s.context==='part'&&s.selected.includes(c.id),attr=`style="--layer:${colors[c.layer-1]}" data-contour="${c.id}" id="contour-${c.id}" role="button" tabindex="0" aria-label="Select ${c.id} ${c.kind}"`;
  const full=path(c,0,1,!can),n=can&&c.kind==='cutoff'?s.micro:0;
  if(can&&s.offset!==0&&c.kind!=='mark')out+=svgPath(path(c,0,1,true),'cv-raw');
  out+=`<g ${attr}>`;
  if(n){const length=2*Math.PI*p.r,w=1/length;for(let j=0;j<n;j++){const a=stateId==='micro-interval'?j*10/length:j/n,b=a+w,next=j===n-1?1:stateId==='micro-interval'?(j+1)*10/length:(j+1)/n;out+=svgPath(path(c,b,next),'cv-wire'+(picked?' selected':''));out+=svgPath(path(c,a,b),'cv-gap');}}
  else out+=svgPath(full,'cv-wire'+(picked?' selected':''));
  out+=svgPath(full,'cv-hit')+'</g>';
  let entry=chart(c,n?1/(2*Math.PI*p.r):0),end=chart(c,1);
  if(can&&s.lead!=='none'&&c.kind!=='mark'){
   const attach=project(entry),leadQ=[entry[0]-3,entry[1]],inP=project(leadQ),outP=project([end[0]+3,end[1]]),exit=project(end);
   const inD=s.lead==='arc'?`M${xy(inP)} Q${xy(project([entry[0]-3,entry[1]+3]))} ${xy(attach)}`:`M${xy(inP)} L${xy(attach)}`;
   out+=svgPath(inD,'cv-lead')+svgPath(`M${xy(exit)} L${xy(outP)}`,'cv-lead out');entry=leadQ;
  }
  const marker=project(entry),ordinal=project(chart(c,.18));
  if(s.showStarts&&can)out+=`<rect class="cv-start" x="${marker[0]-3}" y="${marker[1]-3}" width="6" height="6"/>`;
  if(s.showSerial)out+=`<text class="cv-serial ${picked?'picked':''}" x="${ordinal[0]+8}" y="${ordinal[1]-10}">${i+1}</text>`;
 }
 return out;
}
function render(){
 const p=profile(),cs=s.context==='empty'?[]:contours(),pop=s.fixture==='F05';
 $('document-title').textContent='Laser Tube CAM — Viewport review'+(s.contentRevision!==s.savedRevision?' *':'');
 $('document-status').textContent=s.contentRevision!==s.savedRevision?'Unsaved project changes':'Project saved / clean';
 $('parts-list').innerHTML=s.context==='empty'?'':`<div class="part-row ${s.context==='part'?'current':''}"><input id="check-part" type="checkbox" ${pop?'checked':''} aria-label="Check source part"><span class="part-thumb">◒</span><div class="part-info"><button id="activate-part">${p.name}</button><span>${p.spec}</span><label>Requested <input id="part-demand" type="number" value="${pop?3:1}" readonly aria-label="Requested source part"></label><span>${pop?0:1} unplaced / ${pop?3:1} requested</span></div></div>`;
 $('library-note').textContent=(s.context==='empty'?'0':'1')+' types · demand and stock repeats are separate.';
 $('viewport-title').textContent=s.context==='empty'?'Empty project':s.context==='result'?'Circle D100 · Nest 1':p.name;
 $('viewport-spec').textContent=s.context==='empty'?'Create / Import → Craft → Nest → Sort → Export':s.context==='result'?'1 placement × 1 repeat · stock 6000 mm':`${p.spec} · ${cs.length} source contours`;
 $('context-summary').textContent=s.context==='result'?'Result context · manual stock\n1 placement / stock · 1 repeat':s.context==='empty'?'No source part':'Part context · no result selected';
 $('selection-summary').textContent=`${s.selected.length} selected · ${cs.length} source contours`;
 $('active-layer-label').textContent=`Active view: L${s.activeLayer} · view only`;
 $('assign-reason').textContent=s.context==='part'?'Assign layer… is in Process.':'Activate a source part to assign layers';
 $('bindings').innerHTML=s.context==='part'?cs.map(c=>`<div class="binding cv-binding" data-pick="${c.id}"><i style="background:${colors[c.layer-1]}"></i><span class="${s.selected.includes(c.id)?'picked':''}">${c.id.slice(1)} · ${c.kind.startsWith('analytic-')?'hole':c.kind}</span><span style="margin-left:auto">L${c.layer}</span></div>`).join(''):'';
 $('preview-status').textContent=s.context==='part'?(s.valid?'CAM geometry current · recipe / timed playback unavailable':s.reason):s.context==='result'?'Result source boundaries only · source CAM overlay cleared':'No current part';
 $('identity-summary').textContent=`${s.fixture} · ${s.context}\nContent ${s.contentRevision} · Craft ${s.craftRevision}\n${s.valid&&s.context==='part'?'Current immutable scene':'No current CAM scene'}`;
 $('contours').innerHTML=geometry();
 $('sim-scope').textContent=s.context==='result'?'Result source contours':s.context==='empty'?'No contours':`Part · ${cs.length} contours`;
 $('sim-label').textContent='Idle · 0%';$('sim-play').disabled=true;$('sim-stop').disabled=true;$('sim-speed').disabled=true;$('sim-progress').disabled=true;
 $('results-empty').hidden=pop;
 $('results').innerHTML=pop?[1,2].map((n,i)=>`<tr class="${s.context==='result'&&i===0?'current':''}"><td><input type="checkbox" aria-label="Check result ${n}"> <button class="result-name" data-result="${n}">Circle D100 · Nest ${n}</button><span class="result-state"> · Fresh</span></td><td>1</td><td>${n}</td><td>6000</td><td>${i?5798:5900}</td><td>${i?'3.367':'1.667'}%</td><td><input type="checkbox" ${i?'':'checked'} aria-label="${i?'Unlocked':'Locked'} result ${n}"></td></tr>`).join(''):'';
 $('context-actions').innerHTML=s.context==='result'?'<button id="export-current">Export current result</button><button id="sort-context">Sort current</button>':s.context==='part'?'<button id="cv-manual-stock">Manual stock</button>':'';
 $('placement-strip').hidden=s.context!=='result';$('placement-strip').innerHTML=s.context==='result'?'<button style="flex:0 0 3%">P1</button><span style="flex:1">Remnant · schematic</span>':'';
 $('layer-colors').innerHTML=colors.map((c,i)=>`<button class="layer-color ${s.activeLayer===i+1?'active':''}" id="swatch-${i+1}" style="background:${c}" title="L${i+1} — view only" aria-label="View L${i+1}" data-layer="${i+1}"></button>`).join('');
 $('message').textContent=s.reason|| (s.context==='result'?'Result boundaries · physical placed CAM paths outside V1':s.valid?'Committed CAM geometry · current part only':'Source boundaries only');
 $('event-log').innerHTML=`<p>Review fixture ${s.fixture} · ${stateId}</p><p>Explicit Apply only · no automatic CAM stages</p><p>${s.reason||'Immutable current-part presentation'}</p>`;
 for(const b of document.querySelectorAll('#ribbon button')){const need=b.dataset.requires;b.disabled=(need==='part'||need==='contour')&&s.context!=='part'||need==='result'&&!pop;}
 for(const id of ['sim-play','sim-stop'])$(id).title='Typed geometry does not enable recipe/timed playback';
 $('tube-scene').setAttribute('aria-label','Illustrative projected source contours; not OEM numeric evidence');
 let reason=$('cv-reason');if(!reason){reason=document.createElement('div');reason.id='cv-reason';$('viewport').append(reason);}reason.hidden=!s.reason;reason.textContent=s.reason;
 let legend=$('cv-legend');if(!legend){legend=document.createElement('div');legend.id='cv-legend';$('viewport').append(legend);}legend.hidden=!(s.valid&&s.context==='part');legend.innerHTML='<span style="--role:#00ff00">Assigned layer</span><span style="--role:#ff3e3e">Lead</span><span style="--role:#ff9c36">Beam-off gap</span>';
 document.querySelectorAll('.axis').forEach(x=>x.hidden=!s.showAxes);
 const part=$('activate-part');if(part)part.onclick=()=>{s.context='part';s.selected=[];render();};
 document.querySelectorAll('[data-result]').forEach(b=>b.onclick=()=>{s.context='result';s.selected=[];render();});
 document.querySelectorAll('[data-layer]').forEach(b=>b.onclick=()=>{s.activeLayer=+b.dataset.layer;render();});
 document.querySelectorAll('[data-contour],[data-pick]').forEach(b=>b.onclick=ev=>{ev.stopPropagation();const id=b.dataset.contour||b.dataset.pick;s.selected=s.selected.includes(id)?s.selected.filter(x=>x!==id):[id];render();});
 $('tube-scene').onclick=ev=>{if(!ev.target.closest('[data-contour]')){s.selected=[];render();}};
 renderError();
 document.documentElement.dataset.ready='true'; window.dispatchEvent(new Event('view-fixture-render'));
}

function renderError(){
 $('cv-error-dialog')?.remove();
 if(!errorOpen)return;
 const layer=document.createElement('div');layer.id='cv-error-dialog';
 layer.innerHTML=`<section role="dialog" aria-modal="true" aria-labelledby="cv-error-title" class="cv-craft-dialog">
 <header><span>Batch set microjoints</span><button id="cv-error-close" aria-label="Close microjoints">×</button></header>
 <h3 id="cv-error-title">Batch set microjoints</h3><p class="cv-error-subtitle">Retain small uncut connections on matching contours</p>
 <fieldset class="cv-error-scope"><legend>Applied to</legend><label>Scope<select><option>All current-part graphics</option></select></label><p><input type="checkbox" checked> Cutoff lines <input type="checkbox" checked> Surface holes</p><small>Current part only; never the whole library.</small></fieldset>
 <fieldset class="cv-error-filter"><legend>Type filter</legend><label><input type="checkbox"> Pseudo-cutoff lines</label><p><small>Pseudo-cutoff producer unavailable for current sources.</small></p></fieldset>
 <fieldset class="cv-error-range"><legend>Contour path-length range</legend><label>Apply to<select><option>Any size</option></select></label><label>Minimum path length<input value="0" disabled> mm</label><label>Maximum path length<input value="999" disabled> mm</label><small>Path length along contour, not bounding-box size.</small></fieldset>
 <fieldset class="cv-error-settings"><legend>Microjoint settings</legend><label>Method<select><option>By count</option></select></label><label>Joint count<input id="cv-joint-count" value="1.5"></label><label>Uncut width<input value="1"> mm</label><p><input type="checkbox" checked> Move start to a microjoint</p><small>Apply calculates gaps on supported closed Cut contours.</small></fieldset>
 <p class="cv-craft-error" role="alert">Joint count must be a positive integer</p>
 <footer><span>Staged until Apply</span><button id="cv-error-apply">Apply</button><button id="cv-error-cancel">Cancel</button></footer></section>`;
 document.body.append(layer);
 const close=()=>{errorOpen=false;render();};
 $('cv-error-close').onclick=close;$('cv-error-cancel').onclick=close;
 $('cv-error-apply').onclick=()=>{layer.querySelector('[role=alert]').textContent='Joint count must be a positive integer';};
}

function display(){let menu=$('cv-display');if(menu){menu.remove();return;}menu=document.createElement('div');menu.id='cv-display';menu.className='cv-display';
 menu.innerHTML=[['showBody','Rendering mode'],['showSerial','Serial number'],['showStarts','Path starting'],['showAxes','Coordinate axes']].map(([k,v])=>`<label><input type="checkbox" data-toggle="${k}" ${s[k]?'checked':''}>${v}</label>`).join('');document.body.append(menu);
 menu.querySelectorAll('input').forEach(el=>el.onchange=()=>{s[el.dataset.toggle]=el.checked;render();});}
function snapshot(){return clone(s);}
function begin(kind){draft={kind,token:JSON.stringify([s.context,s.generation,s.contentRevision]),before:snapshot()};return clone(draft);}
function cancel(){draft=null;errorOpen=false;render();return snapshot();}
function apply(values){
 if(!draft)throw Error('No staged review draft');
 if(draft.token!==JSON.stringify([s.context,s.generation,s.contentRevision]))throw Error('Context changed — reopen this dialog');
 if(s.context!=='part')throw Error('Activate a source part');
 if(values.invalid){errorOpen=true;render();return false;}
 const changed=Object.keys(values).some(k=>s[k]!==values[k]);
 if(changed){Object.assign(s,values);s.contentRevision++;s.craftRevision++;}s.valid=true;s.reason='';draft=null;render();return changed;
}
window.ViewFixture={snapshot,contours,project,world,chart,
 select(ids){s.selected=[...ids];render();},
 preference(key,val){if(!['showBody','showSerial','showStarts','showAxes','camera'].includes(key))throw Error('Non-view field');s[key]=val;render();}};
window.CVReview={snapshot,begin,cancel,apply,invalidate(){s.valid=false;s.reason='CAM paths unavailable — inputs changed. Apply Craft to update.';render();},context(v){s.context=v;s.selected=[];if(v!=='part')s.reason='';render();}};
render();$('tool-display').onclick=display;
['tool-start','tool-lead','tool-comp','tool-micro'].forEach(id=>$(id).onclick=()=>{parent.postMessage({type:'CV_EXISTING_CRAFT',operation:id},'*');$('message').textContent='Existing Craft dialog retained · use the separate workflow demo for this review';});
['tool-view','tool-select'].forEach(id=>$(id).onclick=()=>{s.selected=[];render();});
document.addEventListener('keydown',ev=>{if(ev.key==='Escape'){if(errorOpen){errorOpen=false;render();}else $('cv-display')?.remove();}});
if(stateId==='display-menu')display();
window.addEventListener('message',ev=>{
 if(ev.source!==parent||parent===window||ev.data?.type!=='CV_RUN_CHECKS')return;
 const api=window.CVReview,lines=[];
 const check=(name,fn)=>{try{if(!fn())throw Error('assertion failed');lines.push('PASS '+name);}catch(e){lines.push('FAIL '+name+': '+e.message);}};
 let a=api.snapshot();api.begin('lead');api.cancel();check('Cancel preserves complete state',()=>JSON.stringify(a)===JSON.stringify(api.snapshot()));
 api.begin('lead');api.apply({lead:'line'});let b=api.snapshot();check('Apply increments content/Craft once and preserves autoOperations',()=>b.contentRevision===a.contentRevision+1&&b.craftRevision===a.craftRevision+1&&b.autoOperations===0);
 api.begin('lead');api.apply({lead:'line'});check('Unchanged Apply is no-op',()=>JSON.stringify(b)===JSON.stringify(api.snapshot()));
 api.begin('lead');api.apply({invalid:true});let c=api.snapshot();check('Failed Apply retains prior valid scene/revisions',()=>c.valid&&c.lead===b.lead&&c.contentRevision===b.contentRevision&&c.craftRevision===b.craftRevision);
 api.cancel();$('swatch-8').click();let d=api.snapshot();check('Swatch is view-only',()=>d.activeLayer===8&&d.contentRevision===c.contentRevision&&d.craftRevision===c.craftRevision);
 $('contour-c1').dispatchEvent(new MouseEvent('click',{bubbles:true}));let e=api.snapshot();check('Selection is view-only',()=>e.selected.includes('c1')&&e.contentRevision===d.contentRevision&&e.craftRevision===d.craftRevision);
 $('tool-display').click();document.querySelector('[data-toggle=showStarts]').click();let f=api.snapshot();check('Display is view-only',()=>!f.showStarts&&f.contentRevision===e.contentRevision&&f.craftRevision===e.craftRevision);
 $('cv-display')?.remove();api.context('result');check('Result clears current-part markers',()=>!document.querySelector('.cv-start')&&!document.querySelector('.cv-lead'));
 api.context('part');api.invalidate();check('Stale clears committed markers',()=>!document.querySelector('.cv-start')&&!document.querySelector('.cv-lead'));
 api.begin('lead');api.context('empty');let rejected=false;try{api.apply({lead:'arc'});}catch{rejected=true;}check('Context race rejects staged Apply',()=>rejected);
 parent.postMessage({type:'CV_CHECK_RESULTS',lines,passed:lines.length===10&&lines.every(x=>x.startsWith('PASS'))},'*');
});
})();
