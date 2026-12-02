(() => {
 'use strict';const $=s=>document.querySelector(s),copy=x=>JSON.parse(JSON.stringify(x));
 const initial=[{id:0,name:'Circle D100',section:'Circle D100 · t2',length:100,demand:1},{id:1,name:'Stadium W80 × H40',section:'Stadium W80 × H40 · t2',length:100,demand:1},{id:2,name:'straight-D50-t2-L200-X',section:'Circle D50 · t2',length:200,demand:1}];
 const s={parts:copy(initial),checked:new Set(),currentPart:2,results:[],current:-1,selected:new Set(),selectedResults:new Set(),dirty:true,stale:false,manual:null,sequence:[],playing:false,progress:0,speed:1,log:[],saved:null,filename:'Untitled',kind:null,pending:null};let timer;
 const cfg=()=>({scope:'all',stock:s.parts.map(p=>({id:p.id,length:6000,count:999})),gap:2,tail:0,utilization:false,freeRotate:false,disableZ:false,disableY:false});
 const esc=x=>String(x??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
 function log(t){s.log.push(t);s.log=s.log.slice(-8);$('#event-log').innerHTML=s.log.map(t=>'<p>'+esc(t)+'</p>').join('');$('#status').textContent=t;}
 const current=()=>s.results[s.current];const part=id=>s.parts.find(p=>p.id===id);
 const assigned=id=>s.results.reduce((n,r)=>n+r.placements.filter(p=>p===id).length*r.repeats,0);
 const measure=r=>{const sum=r.placements.reduce((n,id)=>n+part(id).length,0),used=sum+Math.max(0,r.placements.length-1)*r.gap;return {sum,used,remaining:r.length-used,utilization:100*used/r.length};};
 function dirty(){s.dirty=true;}
 function orderFor(r){return Array.from({length:r.placements.length*2},(_,i)=>i+1);}
 function activeOrder(){return current()?(current().order||orderFor(current())):[];}
 function renderBase(){
  $('#document-title').textContent='Laser Tube CAM — '+s.filename+(s.dirty?' *':'');$('#dirty-label').textContent=s.dirty?'Unsaved changes':'Demo snapshot retained in this tab';
  $('#parts-list').innerHTML=s.parts.map(p=>`<article class="part-row ${s.currentPart===p.id?'current':''}"><input id="part-check-${p.id}" type="checkbox" aria-label="Check ${esc(p.name)}" ${s.checked.has(p.id)?'checked':''}><span class="part-thumb">◒</span><div class="part-info"><button id="part-${p.id}">${esc(p.name)}</button><span>${esc(p.section)} · L${p.length} mm</span><label>Requested <input id="demand-${p.id}" type="number" value="${p.demand}" min="0" step="1" aria-label="Requested ${esc(p.name)}"></label><span id="remaining-${p.id}">${Math.max(0,p.demand-assigned(p.id))} unplaced / ${p.demand} requested</span></div></article>`).join('');
  for(const p of s.parts){$('#part-check-'+p.id).onchange=e=>{e.target.checked?s.checked.add(p.id):s.checked.delete(p.id);};$('#part-'+p.id).onclick=()=>{if(s.playing||s.manual)return;s.currentPart=p.id;s.current=-1;s.selected.clear();render();};$('#demand-'+p.id).onchange=e=>{const n=Number(e.target.value);if(!Number.isInteger(n)||n<0||n>9999){log('Proposed validation: requested quantity must be an integer 0–9999.');render();return;}p.demand=n;s.stale=s.results.length>0;dirty();render();};}
  $('#library-note').textContent=`${s.parts.length} part types · demand and stock repeats are separate.`;
  $('#results').innerHTML=s.results.map((r,i)=>{const m=measure(r);return `<tr class="${i===s.current?'current':''}"><td><input id="result-check-${i}" aria-label="Check result ${i+1}" type="checkbox" ${s.selectedResults.has(i)?'checked':''}><button id="result-${i}" class="result-name">${esc(r.name)}</button></td><td>${r.repeats}</td><td>${r.placements.length}</td><td>${r.length}</td><td>${m.remaining.toFixed(0)}</td><td>${m.utilization.toFixed(3)}%</td><td><input id="lock-${i}" aria-label="Lock result ${i+1}" type="checkbox" ${r.locked?'checked':''}></td></tr>`;}).join('');
  for(let i=0;i<s.results.length;i++){$('#result-'+i).onclick=()=>{if(s.playing)return;s.current=i;s.selected.clear();s.progress=0;render();};$('#result-check-'+i).onchange=e=>{e.target.checked?s.selectedResults.add(i):s.selectedResults.delete(i);};$('#lock-'+i).onchange=e=>{s.results[i].locked=e.target.checked;dirty();};}
  $('#results-empty').hidden=s.results.length>0;const r=current(),p=r?part(r.profile):part(s.currentPart);
  $('#viewport-title').textContent=r?r.name:p?.name||'Empty CAM workspace';$('#viewport-spec').textContent=r?`${p.section} · ${r.placements.length} placements × ${r.repeats} repeats · stock ${r.length} mm`:p?`${p.section} · length ${p.length} mm`:'';
  $('#context-summary').textContent=r?`${r.placements.length} placements / stock\n${r.repeats} stock repeats\nReserved tail: ${r.tail} mm\nRemnant includes reserved tail\nUsed span: ${measure(r).used} mm (includes spacing)\nOrder: ${activeOrder().join(' → ')}${r.strategy?'\nSort: '+r.strategy+(r.segment&&r.strategy==='face'?' · '+r.segment+' mm':''):''}${s.stale?'\nSTALE — rebuild Nest after document edits':''}`:s.parts.length?'Part context · no result selected':'No parts or results';
  $('#context-actions').innerHTML=r?'<button id="export-current">Export current result</button><button id="sort-context">Sort current</button>':'';if(r){$('#export-current').onclick=()=>open('export');$('#sort-context').onclick=sortMenu;}
  $('#sequence-banner').hidden=!s.manual;$('#sequence-hint').textContent=s.manual?'Manual sort: click contours in order · '+s.manual.join(' → '):'';
  $('#sim-label').textContent=(s.playing?'Playing':s.progress>=100?'Complete':s.progress>0?'Stopped':'Idle')+' · '+Math.floor(s.progress)+'%';$('#sim-progress').value=s.progress;$('#sim-stop').disabled=!s.playing&&s.progress===0;$('#sim-play').disabled=s.playing||!r||!r.placements.length||!!s.manual||s.stale;$('#app').classList.toggle('sim-active',s.playing);$('#app').classList.toggle('manual-active',!!s.manual);$('#sim-progress').disabled=!!s.manual;$('#sim-speed').disabled=!!s.manual;const previewScope=s.playing?(s.simScope||[]):activeOrder().filter(id=>!s.selected.size||s.selected.has(id));$('#sim-scope').textContent=(s.selected.size?'Selected '+previewScope.length+' / '+activeOrder().length:'All '+previewScope.length)+' contours';
  const list=r?orderFor(r):p?[1,2]:[];$('#contours').innerHTML=list.slice(0,8).map((id,i)=>{const many=list.length>2,x=many?210+(i%4)*190:i?720:340,y=many?185+Math.floor(i/4)*140:i?145:305,rx=many?35:55,ry=many?60:92;const simIndex=previewScope.indexOf(id),done=!s.manual&&s.progress>0&&simIndex>=0&&simIndex<Math.floor(previewScope.length*s.progress/100);return `<g transform="rotate(-27 ${x} ${y})"><ellipse class="contour-path ${s.selected.has(id)?'selected':''} ${done?'done':''} ${s.manual?.includes(id)?'manual-picked':''}" cx="${x}" cy="${y}" rx="${rx}" ry="${ry}"/><rect x="${x-2}" y="${y-ry-2}" width="5" height="5" fill="white"/><text class="contour-order" x="${x+4}" y="${y-ry-10}">${s.manual?(s.manual.indexOf(id)>=0?s.manual.indexOf(id)+1:'·'):(r?activeOrder().indexOf(id)+1:id)}</text>${!s.manual&&(s.playing||s.progress>0)&&simIndex>=0&&simIndex===Math.min(previewScope.length-1,Math.floor(previewScope.length*s.progress/100))?`<path class="head-marker" d="M${x-12} ${y-ry-60}h24l-10 56h-4Z"/>`:''}<foreignObject x="${x-rx}" y="${y-ry}" width="${rx*2}" height="${ry*2}"><button xmlns="http://www.w3.org/1999/xhtml" id="contour-${id}" class="hit" aria-label="Select contour ${id}"></button></foreignObject></g>`;}).join('');
  for(const id of list.slice(0,8))$('#contour-'+id).onclick=()=>{if(s.playing)return;if(s.manual){if(!s.manual.includes(id))s.manual.push(id);}else{s.selected.has(id)?s.selected.delete(id):s.selected.add(id);s.progress=0;}render();};
  $('#placement-strip').hidden=!r;$('#placement-strip').innerHTML=r?`${r.placements.map((id,i)=>`<button id="placement-${i}" style="flex:${part(id).length}" title="Placement ${i+1}: ${esc(part(id).name)}">P${i+1}</button>`).join('')}<span style="flex:${Math.max(1,measure(r).remaining-r.tail)}">Remnant</span>${r.tail?`<span class="tail-block" style="flex:${r.tail}">Tail</span>`:''}`:'';
  if(r)for(let i=0;i<r.placements.length;i++)$('#placement-'+i).onclick=()=>placementMenu(i);
  for(const el of document.querySelectorAll('#parts-list input,#results input,.selection-tools button,#new-stock,#place-part,#tool-nest,#tool-sort,#tool-file,#parts-list button,#results button,#placement-strip button,#sort-context,#export-current'))el.disabled=s.playing||!!s.manual;
 }
 const num=(id,label,value,unit='mm')=>`<label>${label}<input type="number" step="any" id="${id}" value="${value}"><span>${unit}</span></label>`;
 const chk=(id,label,on=false,disabled=false)=>`<label><input type="checkbox" id="${id}" ${on?'checked':''} ${disabled?'disabled':''}>${label}</label>`;
 const select=(id,label,options,value)=>`<label>${label}<select id="${id}">${options.map(([v,t])=>`<option value="${v}" ${v===value?'selected':''}>${t}</option>`).join('')}</select></label>`;
 const scope=()=>select('scope','Scope',[['all','All parts'],['checked','Checked parts only']],'all');
 function close(){if($('#flow-dialog').open)$('#flow-dialog').close();if($('#menu-dialog').open)$('#menu-dialog').close();s.kind=null;}
 function cancel(){circleDraft=null;close();s.pending=null;log('Cancel · prior document, results and order preserved.');}
 function err(t){$('#form-error').textContent='Proposed validation: '+t;$('#form-error').hidden=false;}
 function openBase(kind){if(s.playing||s.manual)return;s.kind=kind;$('#flow-dialog').dataset.kind=kind;$('#form-error').hidden=true;$('#dialog-confirm').hidden=false;$('#dialog-confirm').textContent='Confirm';$('#dialog-footnote').textContent='Staged until confirmed';let title='',sub='',html='';
  if(kind==='nest'||kind==='stock'){const c=s.lastConfig||cfg();title=kind==='nest'?'Auto nest':'Create manual stock';sub=kind==='nest'?'Specify part scope and stock, then confirm to nest':'Create an empty stock result; place parts in a separate step';html=`<div class="columns"><div class="stack"><fieldset><legend>Applied to</legend>${kind==='nest'?scope():select('stock-profile','Section',s.parts.map(p=>[String(p.id),p.section]),String(s.currentPart))}<p class="field-note">${kind==='stock'?'Creates one empty stock repeat; existing results are retained.':s.results.length?'Replaces all unlocked results on Confirm, including manual stock and results outside the checked scope. Locked results are retained.':'Demand is separate from stock availability.'}</p></fieldset><table><thead><tr><th>Section</th><th>Stock length</th><th>Available</th></tr></thead><tbody>${s.parts.map(p=>{const row=c.stock.find(x=>x.id===p.id)||{length:6000,count:999};return `<tr><td>${esc(p.section)}</td><td><input id="stock-length-${p.id}" type="number" value="${row.length}" aria-label="Stock length ${esc(p.section)}"></td><td><input id="stock-count-${p.id}" type="number" value="${row.count}" aria-label="Available stock ${esc(p.section)}"></td></tr>`;}).join('')}</tbody></table><fieldset><legend>Tail placement</legend>${chk('tail-placement','Place specific parts in tail',false,true)}<p class="field-note">Advanced tail strategy deferred.</p></fieldset></div><div class="stack"><fieldset><legend>Nest parameters</legend>${num('gap','Part spacing',c.gap)}${num('tail','Reserved tail',c.tail)}${chk('utilization','Prioritize utilization',c.utilization)}${chk('free-rotate','Free rotation (circle)',c.freeRotate)}${chk('disable-z','Disable Z rotation',c.disableZ)}${chk('disable-y','Disable Y rotation',c.disableY)}</fieldset><fieldset><legend>Common-line type</legend>${chk('identical','Identical common-line',false,true)}${chk('island','Island common-line',false,true)}<p class="field-note">Deferred · separate contours in this review.</p></fieldset></div></div>`;}
  if(kind==='face'){title='Sort by face';sub='Group contours by face within each segment';html=num('segment-length','Segment length',100)+'<p class="field-note">Review ordering intent; face optimization is not calculated.</p>';}
  if(kind==='save'){title='Save project snapshot';sub='Review-only snapshot retained in this tab';html='<p class="field-note" id="save-next">'+(s.pending?'Continue with '+(s.pending==='new'?'New project':'Open project')+' after retaining this snapshot.':'Retain a review snapshot in this tab.')+'</p><label class="long-label">File name<input class="filename" id="filename" value="tube-job.review.json"></label><div class="meta-preview">'+esc(`${s.parts.length} part types\n${s.results.length} nesting results\nIncludes demand / stock / order / Craft metadata\nNo disk file is written by this review`)+'</div>';$('#dialog-confirm').textContent='Retain snapshot';}
  if(kind==='open'){title='Open project';sub='Choose a review fixture or the snapshot retained in this tab';html='<button type="button" class="file-tile active" id="open-fixture">◇ Tube job · 3-part review fixture</button>'+ (s.saved?'<button type="button" class="file-tile" id="open-saved">◇ '+esc(s.saved.name)+' · retained snapshot</button>':'')+'<div class="meta-preview" id="open-preview">3 part types · no nesting results<br>Static fixture; no filesystem parsing</div>';s.openChoice='fixture';$('#dialog-confirm').textContent='Open';}
  if(kind==='dirty'){title='Unsaved changes';sub='Keep a review snapshot before changing the document?';html='<p>Current demand, results and order have unsaved changes.</p><button type="button" class="file-tile" id="discard-changes">Discard demo changes and continue</button>';$('#dialog-confirm').textContent='Save demo snapshot';}
  if(kind==='export'){title='Export processing package';sub='Target .ltcp package · explicit export after Nest and Sort';html=select('export-scope','Results',[['current','Current result'],['selected','Checked results'],['all','All results']],'current')+'<label class="long-label">File name<input id="filename" class="filename" value="tube-job.ltcp"></label><div class="meta-preview">'+esc(`${s.results.length} available results\n${s.stale?'STALE — rebuild Nest first':'Review-only package summary'}\nTarget .ltcp; OEM manual describes .epf\nNo calculated toolpaths or machine-ready file in this HTML`)+'</div>';$('#dialog-confirm').textContent='Build review preview';}
  if(kind==='receipt'){title='Export review preview';sub='No file was written';html='<div id="export-preview" class="meta-preview">'+esc(s.exportText)+'</div>';$('#dialog-confirm').textContent='Done';}
  if(kind==='notice'){title='Review scope';sub='Selected branch';html='<p>'+esc(s.notice)+'</p>';$('#dialog-confirm').textContent='OK';}
  $('#dialog-title').textContent=title;$('#dialog-heading').textContent=title;$('#dialog-subtitle').textContent=sub;$('#dialog-content').innerHTML=html;$('#flow-dialog').showModal();
  if(kind==='open'){const choose=which=>{s.openChoice=which;$('#open-fixture').classList.toggle('active',which==='fixture');$('#open-saved')?.classList.toggle('active',which==='saved');$('#open-preview').textContent=which==='saved'?'Retained snapshot: '+s.saved.data.results.length+' results · demand / stock / order / Craft; no disk read':'Static 3-part review fixture; no nesting results';};$('#open-fixture').onclick=()=>choose('fixture');if(s.saved)$('#open-saved').onclick=()=>choose('saved');}
  if(kind==='dirty')$('#discard-changes').onclick=()=>{const next=s.pending;close();s.pending=null;transition(next);};
 }
 function notice(t){s.notice=t;open('notice');}
 function readConfig(){return {scope:$('#scope')?.value||'all',stock:s.parts.map(p=>({id:p.id,length:Number($('#stock-length-'+p.id).value),count:Number($('#stock-count-'+p.id).value)})),gap:Number($('#gap').value),tail:Number($('#tail').value),utilization:$('#utilization').checked,freeRotate:$('#free-rotate').checked,disableZ:$('#disable-z').checked,disableY:$('#disable-y').checked};}
 function validate(c,targets){if(!targets.length)return 'Check at least one part.';if(!Number.isFinite(c.gap)||c.gap<0||!Number.isFinite(c.tail)||c.tail<0)return 'Spacing / tail must be finite and non-negative.';for(const p of targets){const row=c.stock.find(x=>x.id===p.id);if(!Number.isFinite(row.length)||row.length<=0||!Number.isInteger(row.count)||row.count<0||row.count>9999||c.tail>=row.length)return 'Use positive stock length, integer availability 0–9999 and tail smaller than stock length.';if(p.demand>0&&Math.floor((row.length-c.tail+c.gap)/(p.length+c.gap))<1)return 'Part does not fit usable stock length.';}return '';}
 function nesting(c){
 for(const p of s.parts){const locked=s.results.filter(r=>r.locked&&r.placements.includes(p.id));if(locked.reduce((n,r)=>n+r.placements.filter(id=>id===p.id).length*r.repeats,0)>p.demand)return 'Locked placements exceed demand. Unlock the affected results before rebuild.';if(locked.some(r=>(r.revision||0)!==(p.revision||0)))return 'Locked result has stale Craft revision. Unlock it before rebuild.';}
 const targets=s.parts.filter(p=>c.scope==='all'||s.checked.has(p.id));const e=validate(c,targets);if(e)return e;const keep=s.results.filter(r=>r.locked),built=[];for(const p of targets){const row=c.stock.find(x=>x.id===p.id),cap=Math.floor((row.length-c.tail+c.gap)/(p.length+c.gap));let n=Math.max(0,p.demand-keep.reduce((k,r)=>k+r.placements.filter(id=>id===p.id).length*r.repeats,0));if(n===0)continue;const needed=Math.ceil(n/cap);if(needed>row.count)return 'Insufficient stock availability. No results changed.';let j=1;while(n>0){const count=Math.min(cap,n),repeats=count===cap?Math.floor(n/cap):1;const r={name:p.section+' · Nest '+j++,profile:p.id,length:row.length,tail:c.tail,gap:c.gap,repeats,placements:Array(count).fill(p.id),locked:false};resultMeta(r);r.order=orderFor(r);built.push(r);n-=count*repeats;}}
  s.results=[...keep,...built];s.current=s.results.length?Math.max(0,s.results.length-1):-1;s.selectedResults.clear();s.selected.clear();s.lastConfig=copy(c);s.stale=false;dirty();log('Nest complete · '+s.results.length+' fixture result(s); Sort remains a separate step.');return '';}
 function snapshot(){return copy({parts:s.parts,results:s.results,current:s.current,currentPart:s.currentPart,stale:s.stale,lastConfig:s.lastConfig||null,nextResultId:s.nextResultId||1});}
 function load(data){Object.assign(s,copy(data));s.checked.clear();s.selected.clear();s.selectedResults.clear();s.progress=0;s.manual=null;}
 function transition(to){if(to==='new'){load({parts:[],results:[],current:-1,currentPart:0,stale:false,lastConfig:null});s.filename='Untitled';s.dirty=false;render();log('New empty review document.');}else open('open');}
 function request(to){stop();if(s.dirty){s.pending=to;open('dirty');}else transition(to);}
 function confirmBase(){const kind=s.kind;
  if(kind==='nest'){const e=nesting(readConfig());if(e)return err(e);close();render();return;}
  if(kind==='stock'){const c=readConfig(),id=Number($('#stock-profile').value),p=part(id),e=validate(c,p?[p]:[]);if(e)return err(e);const row=c.stock.find(x=>x.id===id);if(row.count<1)return err('At least one stock repeat is required.');s.results.push({name:p.section+' · Manual stock',profile:id,length:row.length,tail:c.tail,gap:c.gap,repeats:1,placements:[],locked:false,order:[]});s.current=s.results.length-1;dirty();close();render();log('Manual stock created; use Place part as a separate step.');return;}
  if(kind==='face'){const n=Number($('#segment-length').value);if(!Number.isFinite(n)||n<=0)return err('Segment length must be finite and positive.');if(!current())return err('Select a result first.');current().strategy='face';current().segment=n;current().order=orderFor(current());dirty();close();render();log('Face-sort intent applied · fixed fixture sequence.');return;}
  if(kind==='dirty'){close();open('save');return;}
  if(kind==='save'){const name=$('#filename').value.trim();if(!/^[^<>:"/\\|?*]+\.review\.json$/i.test(name))return err('Use a filename ending in .review.json (no path).');s.saved={name,data:snapshot()};s.filename=name;s.dirty=false;const next=s.pending;s.pending=null;close();render();log('Review snapshot retained in this tab; no disk write.');if(next)transition(next);return;}
  if(kind==='open'){if(s.openChoice==='saved')load(s.saved.data);else load({parts:copy(initial),results:[],current:-1,currentPart:2,stale:false,lastConfig:null});s.filename=s.openChoice==='saved'?s.saved.name:'Tube job fixture';s.dirty=false;close();render();log('Opened review snapshot/fixture; no filesystem parsing.');return;}
  if(kind==='export'){const name=$('#filename').value.trim();if(!/^[^<>:"/\\|?*]+\.ltcp$/i.test(name))return err('Use a filename ending in .ltcp (no path).');if(s.stale)return err('Nesting results are stale. Rebuild Nest first.');const which=$('#export-scope').value;const rows=s.results.filter((_,i)=>which==='all'||which==='current'&&i===s.current||which==='selected'&&s.selectedResults.has(i));if(!rows.length||rows.some(r=>!r.placements.length))return err('Select at least one non-empty nesting result.');s.exportText=`REVIEW SUMMARY ONLY — not a machine-ready LTCP file\nRequested name: ${name}\nScope: ${which}\nResults: ${rows.length}\n`+rows.map(r=>`Result ${s.results.indexOf(r)+1} · ${r.name}\n${r.placements.length} placements × ${r.repeats} repeats; Order: ${r.order.join('→')}\nStock: ${r.length} mm · Spacing: ${r.gap} mm · Reserved tail: ${r.tail} mm\nUsed span: ${measure(r).used} mm · Remnant: ${measure(r).remaining} mm\nCraft revision: ${r.revision} · source p${r.profile} · ${craftText(r.craftSnapshot)}`).join('\n\n')+'\n\nToolpaths / layers / normals / units validation: OPEN\nNo file written; no machine connection.';close();open('receipt');return;}
  close();
 }
 function menu(title,items){$('#menu-content').classList.remove('review-grid');if(s.playing)return;$('#menu-title').textContent=title;$('#menu-content').innerHTML=items.map(([id,t])=>`<button id="${id}">${t}</button>`).join('');$('#menu-dialog').showModal();}
 const choice=(id,fn)=>{$('#'+id).onclick=()=>{close();fn();};};
 function sortMenu(){if(s.playing||s.manual)return;if(!current()||!current().placements.length)return notice('Select a non-empty nesting result first.');if(s.stale)return notice('Rebuild stale Nest results first.');menu('Sort',[['sort-y','Sort along Y axis'],['sort-face','Sort by face…'],['sort-manual','Manual sort']]);choice('sort-y',()=>{current().order=orderFor(current());current().strategy='Y';dirty();render();log('Y-order fixture applied.');});choice('sort-face',()=>open('face'));choice('sort-manual',()=>{s.manual=[];render();log('Manual order: select contours, then Finish order or Cancel.');});}
 function placementMenu(i){const r=current();if(s.playing||s.manual||s.stale)return;menu('Placement '+(i+1),[['move-before','Move one position earlier'],['move-after','Move one position later'],['remove-placement','Remove from current stock']]);for(const [id,delta]of [['move-before',-1],['move-after',1]])choice(id,()=>{const j=Math.max(0,Math.min(r.placements.length-1,i+delta));[r.placements[i],r.placements[j]]=[r.placements[j],r.placements[i]];[r.placementKeys[i],r.placementKeys[j]]=[r.placementKeys[j],r.placementKeys[i]];r.order=orderFor(r);dirty();render();log('Placement position updated in fixture.');});choice('remove-placement',()=>{r.placements.splice(i,1);r.placementKeys.splice(i,1);r.order=orderFor(r);s.selected.clear();dirty();render();log('Placement removed from review stock; requested demand retained.');});}
 function place(){if(s.playing||s.manual)return;if(s.stale)return notice('Rebuild stale Nest results first.');const r=current(),ids=[...s.checked];if(!r)return notice('Create/select manual stock first.');if(ids.length!==1)return notice('Check exactly one part to place.');const p=part(ids[0]);if(p.id!==r.profile)return notice('Section mismatch: part and stock must have the same profile.');if(assigned(p.id)+r.repeats>p.demand)return notice('Requested demand is already placed.');if(measure(r).used+(r.placements.length?r.gap:0)+p.length>r.length-r.tail+1e-8)return notice('Insufficient usable stock length.');r.placements.push(p.id);r.order=orderFor(r);s.stale=false;dirty();render();log('Part placed in current stock; no automatic sorting.');}
 function fileMenu(){if(s.playing||s.manual)return;menu('Files',[['file-new','New project…'],['file-open','Open review project…'],['file-save','Save project snapshot…'],['file-export','Export processing package…']]);choice('file-new',()=>request('new'));choice('file-open',()=>request('open'));choice('file-save',()=>open('save'));choice('file-export',()=>open('export'));}
 function stop(){clearInterval(timer);s.playing=false;render();}
 function play(){const r=current();if(!r||!r.placements.length||s.stale||s.manual)return;if(s.progress>=100)s.progress=0;s.simScope=activeOrder().filter(id=>!s.selected.size||s.selected.has(id));s.playing=true;log('Simulation preview · '+s.simScope.length+' contour(s), no machine motion.');render();clearInterval(timer);timer=setInterval(()=>{s.progress=Math.min(100,s.progress+2*s.speed);if(s.progress>=100){stop();log('Simulation complete.');}else render();},160);}
 function sourceFixture(){s.parts=[copy(initial[0])];s.results=[];s.current=-1;s.currentPart=0;nesting(cfg());s.results[0].locked=true;s.parts[0].demand=3;nesting(cfg());}
 const states=["workspace","part-context","selected","add-menu","display-menu","view-menu","layer","dirty","notice","chooser","diameter","parameters","diameter-error","parameter-error","circle-created","import-bridge","compensation","crafted","nested","craft-stale","locked-stale","locked-demand","retained","export-preview"];
 function reviewMenu(){stop();menu('Review states · outside product UI',states.map(x=>['state-'+x,x]));$('#menu-content').classList.add('review-grid');for(const v of states)choice('state-'+v,()=>location.href=location.pathname+'?state='+v);}
 function initialize(){render();for(const [id,fn]of [['tool-nest',()=>s.parts.length?open('nest'):notice('Add/import parts before Nest.')],['tool-sort',sortMenu],['tool-file',fileMenu],['new-stock',()=>s.parts.length?open('stock'):notice('Add/import parts first.')],['place-part',place],['all-parts',()=>{s.parts.forEach(p=>s.checked.add(p.id));render();}],['no-parts',()=>{s.checked.clear();render();}],['review-states',reviewMenu],['sim-play',play],['sim-stop',()=>{stop();log('Simulation stopped; Nest/order unchanged.');}],['manual-apply',()=>{const r=current();r.order=[...s.manual,...orderFor(r).filter(id=>!s.manual.includes(id))];r.strategy='manual';s.manual=null;dirty();render();log('Manual order applied.');}],['manual-cancel',()=>{s.manual=null;render();log('Manual order canceled; prior sequence preserved.');}]])$('#'+id).onclick=fn;
  for(const el of document.querySelectorAll('#ribbon button'))if(!el.onclick){el.disabled=true;el.title='Outside B04–B06 review';}
  $('#sim-speed').onchange=e=>{s.speed=Number(e.target.value);};$('#sim-progress').oninput=e=>{s.progress=Number(e.target.value);render();};
  for(const el of document.querySelectorAll('[data-close]'))el.onclick=cancel;for(const d of document.querySelectorAll('dialog'))d.oncancel=e=>{e.preventDefault();cancel();};$('#flow-form').onsubmit=e=>{e.preventDefault();confirm();};document.addEventListener('keydown',e=>{if(e.key==='Escape'&&s.manual){s.manual=null;render();log('Manual order canceled.');}});
  workflowInitial(new URLSearchParams(location.search).get('state')||'workspace');
 }
// Inserted inside the local review IIFE; no production/CAD/file API.
const view={serial:true,starts:true,axes:true,preset:'Full',layer:1};
let circleDraft=null;
const bareCraft=()=>({1:null,2:null});
const craftText=craft=>[1,2].map(id=>'Contour '+id+': '+(craft?.[id]?craft[id].effective+' compensation '+craft[id].offset+' mm':'no compensation')).join('; ');
function partMeta(p){p.revision??=0;p.craft??=bareCraft();return p;}
function resultMeta(r){
 s.nextResultId??=1;r.uid??='r'+s.nextResultId++;r.revision??=partMeta(part(r.profile)).revision;
 r.craftSnapshot??=copy(part(r.profile).craft);
 if(!r.placementKeys||r.placementKeys.length!==r.placements.length)r.placementKeys=r.placements.map((_,i)=>r.uid+':slot'+(i+1));
 return r;
}
function contourKey(id,r=current()){
 if(!r)return 'p'+s.currentPart+':c'+id;
 const slot=Math.floor((id-1)/2),end=(id-1)%2+1;
 return r.placementKeys[slot]+' → p'+r.placements[slot]+':c'+end;
}
function render(){
 s.parts.forEach(partMeta);s.results.forEach(resultMeta);renderBase();
 const r=current(),p=part(r?r.profile:s.currentPart);
 if(!r)$('#sim-scope').textContent=p?(s.selected.size?'Part · '+s.selected.size+' selected':'Part · 2 contours'):'No contours';
 for(const id of (r?orderFor(r):p?[1,2]:[]).slice(0,8)){
  const button=$('#contour-'+id);if(button){button.dataset.contourKey=contourKey(id);button.title=contourKey(id);}
 }
 for(const el of document.querySelectorAll('.contour-order'))el.style.display=view.serial?'':'none';
 for(const el of document.querySelectorAll('#contours>g>rect'))el.style.display=view.starts?'':'none';
 $('.axis').style.display=view.axes?'':'none';
 $('#contours').style.transform=({Full:'',Front:'scale(.9,1)',Rear:'scale(-.9,1)',Left:'rotate(-10deg)',Right:'rotate(10deg)',Top:'scale(1,.65)',Bottom:'scale(1,-.65)'})[view.preset];$('#contours').style.transformOrigin='center';
 $('#view-state').textContent=`${view.preset} schematic · Layer ${view.layer}`;
 $('#identity-summary').textContent=p?(r?`Result ${r.uid} · Craft revision ${r.revision} / current ${p.revision}\n`:'Part p'+p.id+' · Craft revision '+p.revision+'\n')+(r?orderFor(r).map(id=>contourKey(id)).join('\n'):[1,2].map(id=>`p${p.id}:c${id} · Compensation: ${p.craft[id]?p.craft[id].effective+' '+p.craft[id].offset+' mm':'none'}`).join('\n')):'No current part';
 for(const p of s.parts)$('#part-'+p.id).onclick=()=>{if(s.playing||s.manual)return;s.currentPart=p.id;s.current=-1;s.selected.clear();s.progress=0;render();};
 for(const el of document.querySelectorAll('.layer-color')){el.disabled=s.playing||!!s.manual;el.classList.toggle('active',el.id==='layer-'+view.layer);el.onclick=()=>{view.layer=Number(el.id.slice(6));render();log('Active view layer only; contours and process assignment unchanged.');};}
 const handlers={
  'tool-add':addMenu,'tool-select':selectMenu,'tool-display':displayMenu,'tool-view':viewMenu,
  'tool-comp':()=>open('compensation'),'tool-help':()=>notice('B07 integrates Circle, one STEP fixture and Compensation. Other B02/B03 screens remain separate approved references; no CAD solver or file output.')
 };
 for(const [id,fn]of Object.entries(handlers)){const el=$('#'+id);el.disabled=s.playing||!!s.manual;el.onclick=fn;}
 $('#tube-scene').onclick=e=>{if(e.target.id==='tube-scene'&&!s.playing&&!s.manual){s.selected.clear();s.progress=0;render();}};
}
function addMenu(){menu('Add part',[['add-standard','Add standard part…'],['add-import','Add from file…'],['add-deferred','Other authoring tools…']]);choice('add-standard',()=>{circleDraft={diameter:100,length:100,wall:2,leftAxis:'Z',leftAngle:0,rightAxis:'Z',rightAngle:0};open('chooser');});choice('add-import',()=>{s.importPicked=false;open('import-bridge');});choice('add-deferred',()=>notice('Wrapping, Draw, Railing, Quick create and Stair are separate future scopes. Document preserved.'));}
function selectMenu(){menu('Select',[['select-contours','Select all contours'],['reverse-contours','Reverse selection'],['clear-contours','Deselect contours']]);const ids=()=>current()?orderFor(current()):part(s.currentPart)?[1,2]:[];choice('select-contours',()=>{s.selected=new Set(ids());render();});choice('reverse-contours',()=>{s.selected=new Set(ids().filter(id=>!s.selected.has(id)));render();});choice('clear-contours',()=>{s.selected.clear();render();});}
function displayMenu(){menu('Display',[['display-serial',(view.serial?'✓ ':'')+'Serial number'],['display-starts',(view.starts?'✓ ':'')+'Path starting'],['display-axes',(view.axes?'✓ ':'')+'Coordinate axes']]);for(const [id,key]of [['display-serial','serial'],['display-starts','starts'],['display-axes','axes']])choice(id,()=>{view[key]=!view[key];render();log('View overlay changed; document unchanged.');});}
function viewMenu(){const names=['Front','Rear','Left','Right','Top','Bottom','Full'];menu('Schematic view',names.map(n=>['view-'+n.toLowerCase(),n+' view']));for(const n of names)choice('view-'+n.toLowerCase(),()=>{view.preset=n;render();log(n+' illustrative preset; not a CAD camera.');});}
function stagedCircle(){
 for(const [key,id]of [['length','tube-length'],['wall','tube-wall'],['leftAngle','left-angle'],['rightAngle','right-angle']])if($('#'+id))circleDraft[key]=Number($('#'+id).value);
 for(const [key,id]of [['leftAxis','left-axis'],['rightAxis','right-axis']])if($('#'+id))circleDraft[key]=$('#'+id).value;
}
function appendPart(p){
 const id=s.parts.reduce((m,p)=>Math.max(m,p.id+1),0);p=partMeta({...p,id,demand:1});s.parts.push(p);s.currentPart=id;s.current=-1;s.selected.clear();s.progress=0;s.stale=s.results.length>0;dirty();close();render();log('Part appended · no automatic Craft, Nest, Sort or Export.');
}
function customDialog(kind,title,subtitle,html,confirmLabel){
 openBase('notice');s.kind=kind;$('#flow-dialog').dataset.kind=kind;$('#dialog-title').textContent=title;$('#dialog-heading').textContent=title;$('#dialog-subtitle').textContent=subtitle;$('#dialog-content').innerHTML=html;$('#dialog-confirm').textContent=confirmLabel;
}
function open(kind){
 if(s.playing||s.manual)return;
 if(kind==='chooser'){
  circleDraft??={diameter:100,length:100,wall:2,leftAxis:'Z',leftAngle:0,rightAxis:'Z',rightAngle:0};
  customDialog(kind,'Standard part','Staged until final Next',`<div class="profiles">${['Circle','Square','Rectangle','Ellipse','Stadium'].map(n=>`<button type="button" id="profile-${n.toLowerCase()}"><span>${'<svg viewBox="0 0 80 70" width="72" height="64" fill="none" stroke-width="2" stroke="'+({Circle:'#e87842',Square:'#008d25',Rectangle:'#314fe5',Ellipse:'#942195',Stadium:'#e23a28'})[n]+'">'+({Circle:'<circle cx="40" cy="35" r="27"/>',Square:'<rect x="13" y="8" width="54" height="54" rx="4"/>',Rectangle:'<rect x="7" y="14" width="66" height="42" rx="4"/>',Ellipse:'<ellipse cx="40" cy="35" rx="33" ry="22"/>',Stadium:'<rect x="7" y="14" width="66" height="42" rx="21"/>'})[n]+'</svg>'}</span>${n}</button>`).join('')}</div>`,'Next');$('#dialog-confirm').hidden=true;
  $('#profile-circle').onclick=()=>{close();open('diameter');};for(const n of ['square','rectangle','ellipse','stadium'])$('#profile-'+n).onclick=()=>{close();notice('This integrated Circle branch does not repeat the separate approved B02 '+n+' forms. Cancel preserves the document.');};return;
 }
 if(kind==='diameter'){
  customDialog(kind,'Circle diameter','Observed native value100 mm; input limits are target proposals',num('outside-diameter','Outside diameter',circleDraft.diameter)+'<button type="button" id="wizard-back" class="secondary">Back</button>','Next');$('#wizard-back').onclick=()=>{circleDraft.diameter=Number($('#outside-diameter').value);close();open('chooser');};return;
 }
 if(kind==='parameters'){
  customDialog(kind,'Tube and end surfaces','Values retained through Back; geometry remains schematic',num('tube-length','Tube length',circleDraft.length)+num('tube-wall','Tube wall',circleDraft.wall)+`<div class="end-columns"><fieldset><legend>Left end</legend>${select('left-axis','Active axis',[['X','X'],['Z','Z']],circleDraft.leftAxis)}${num('left-angle','Angle',circleDraft.leftAngle,'°')}</fieldset><fieldset><legend>Right end</legend>${select('right-axis','Active axis',[['X','X'],['Z','Z']],circleDraft.rightAxis)}${num('right-angle','Angle',circleDraft.rightAngle,'°')}</fieldset></div><button type="button" id="wizard-back" class="secondary">Back</button>`,'Next · create part');$('#wizard-back').onclick=()=>{stagedCircle();close();open('diameter');};return;
 }
 if(kind==='import-bridge'){
  customDialog(kind,'Add from file','Static recognized fixture · no filesystem picker or STEP parser','<button type="button" class="file-tile" id="choose-step">straight-D50-t2-L200-X.step · fixture</button><div id="import-summary" class="meta-preview">Choose the fixture before Open.</div>'+select('import-axis','Extrusion direction',[['Auto','Auto'],['X','X'],['Z','Z']],'Auto')+chk('import-holes','Recognize nested holes')+chk('import-layers','Recognize marking layers'),'Open fixture');$('#choose-step').onclick=()=>{s.importPicked=true;$('#choose-step').classList.add('active');$('#import-summary').textContent='Recognized fixture: Circle D50 · t2 · L200 mm · no geometry calculated';};return;
 }
 if(kind==='compensation'){
  if(current())return notice('Choose a library part before editing Craft in B07. Editing a result directly is a separate unresolved scope.');
  if(!part(s.currentPart))return notice('Create/import a part before Craft.');
  customDialog(kind,'Cutting seam compensation','Current part only · offset intent, no calculated geometry',num('comp-offset','Compensation',.15)+select('comp-mode','Style',[['auto','Automatic'],['inward','Inward'],['outward','Outward']],'auto')+select('craft-scope','Applied to',[['all','All contours in current part'],['selected','Selected contours']],'all')+chk('comp-cutoffs','Apply to cutoff lines',true)+chk('comp-holes','Apply to holes',true)+'<p class="field-note">Two cutoff contours, no holes in this fixture. Apply increments Craft revision and marks existing results stale. Cancel preserves committed values.</p>','Apply');return;
 }
 openBase(kind);
}
function confirm(){
 if(s.kind==='diameter'){
  const n=Number($('#outside-diameter').value);if(!Number.isFinite(n)||n<=0)return err('Outside diameter must be finite and positive.');circleDraft.diameter=n;close();open('parameters');return;
 }
 if(s.kind==='parameters'){
  stagedCircle();const c=circleDraft;if(!Number.isFinite(c.length)||c.length<=0||!Number.isFinite(c.wall)||c.wall<=0||c.wall>=c.diameter/2||![c.leftAngle,c.rightAngle].every(a=>Number.isFinite(a)&&a>-90&&a<90))return err('Use positive length and wall smaller than radius; end angles strictly between -90° and90°.');
  const cCopy=copy(c);circleDraft=null;appendPart({name:'Circle D'+cCopy.diameter,section:'Circle D'+cCopy.diameter+' · t'+cCopy.wall,length:cCopy.length,dimensions:cCopy,origin:'Standard Circle fixture'});return;
 }
 if(s.kind==='import-bridge'){
  if(!s.importPicked)return err('Choose the recognized fixture first.');
  appendPart({name:'straight-D50-t2-L200-X',section:'Circle D50 · t2',length:200,dimensions:{diameter:50,wall:2,length:200},origin:'Static STEP review fixture',importOptions:{axis:$('#import-axis').value,nestedHoles:$('#import-holes').checked,markingLayers:$('#import-layers').checked}});return;
 }
 if(s.kind==='compensation'){
  const offset=Number($('#comp-offset').value);if(!Number.isFinite(offset)||offset<0)return err('Compensation must be finite and non-negative.');
  const targets=[1,2].filter(id=>$('#craft-scope').value==='all'||s.selected.has(id));if(!targets.length)return err('Select at least one contour.');if(!$('#comp-cutoffs').checked)return err('No matching cutoff contours.');
  const p=partMeta(part(s.currentPart)),mode=$('#comp-mode').value;for(const id of targets)p.craft[id]={mode,effective:mode==='auto'?'outward':mode,offset};p.revision++;if(s.results.some(r=>r.placements.includes(p.id)))s.stale=true;dirty();close();render();log('Craft applied to part p'+p.id+' · revision '+p.revision+'; existing affected results stale.');return;
 }
 confirmBase();
}
function workflowInitial(v){
 sourceFixture();s.current=1;s.currentPart=0;render();
 if(v==='new-empty'){transition('new');return;}
 if(['part-context','selected','compensation','crafted','craft-stale','locked-stale','retained'].includes(v)){s.current=-1;render();}
 if(v==='selected'){s.selected=new Set([1]);render();}
 if(v==='add-menu')addMenu();if(v==='display-menu')displayMenu();if(v==='view-menu')viewMenu();if(v==='layer'){view.layer=4;render();}if(v==='dirty'){s.pending='new';open('dirty');}if(v==='notice')notice('Deferred authoring tools are outside this integrated review. Existing document preserved.');
 if(['chooser','diameter','parameters','diameter-error','parameter-error'].includes(v)){circleDraft={diameter:100,length:100,wall:2,leftAxis:'Z',leftAngle:0,rightAxis:'Z',rightAngle:0};open(v==='diameter-error'?'diameter':v==='parameter-error'?'parameters':v);if(v==='diameter-error'){$('#outside-diameter').value=0;confirm();}if(v==='parameter-error'){$('#tube-wall').value=60;confirm();}}
 if(v==='circle-created'){transition('new');circleDraft={diameter:100,length:100,wall:2,leftAxis:'Z',leftAngle:0,rightAxis:'Z',rightAngle:0};open('parameters');confirm();}
 if(v==='import-bridge'){s.importPicked=false;open('import-bridge');}
 if(v==='compensation')open('compensation');
 if(['crafted','craft-stale','locked-stale','retained'].includes(v)){open('compensation');confirm();}
 if(v==='craft-stale'){s.current=1;render();}
 if(v==='locked-stale'){open('nest');confirm();}
 if(v==='locked-demand'){s.parts[0].demand=0;s.stale=true;render();open('nest');confirm();}
 if(v==='retained'){open('save');confirm();open('open');$('#open-saved').click();}
 if(v==='export-preview'){open('export');$('#export-scope').value='all';confirm();}
 log('B07 shared review model · explicit Create/Import → Craft → Nest → Sort/Simulation → Export.');
}

 initialize();
})();
