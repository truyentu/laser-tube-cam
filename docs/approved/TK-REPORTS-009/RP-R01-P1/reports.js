/* Local Reports review. No disk/output/config writes or external connections. */
(()=>{
'use strict';
const $=s=>document.querySelector(s),M=ReportsModel,q=new URLSearchParams(location.search);
const esc=x=>String(x??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmt=x=>Number(x).toLocaleString('en-US',{useGrouping:false,maximumFractionDigits:3});
const na='<span class="rp-unknown">Not available</span>';
let snapshot=null,before=null,template='simple',lastFocus=null;
document.body.insertAdjacentHTML('beforeend',`<section id="rp-window" class="rp-window" role="dialog" aria-modal="true" aria-label="Nesting report" hidden>
 <header class="rp-title"><span class="rp-mark">▣</span>Nesting report<button id="rp-close" aria-label="Close Nesting report">×</button></header>
 <div class="rp-body"><aside class="rp-sidebar"><div class="rp-template-tools"><button id="rp-import-template" data-rp-deferred="Import template">Import template</button><button id="rp-export-template" data-rp-deferred="Export template">Export template</button></div><div class="rp-tree" role="tablist" aria-label="Report templates"><button id="rp-simple" role="tab" aria-selected="true">▤ Simple template</button><button id="rp-detailed" role="tab" aria-selected="false">▤ Detailed template</button><strong>User template</strong></div><button id="rp-quotation" class="rp-quote" data-rp-deferred="Quotation config">Quotation config<span>⚒</span></button></aside>
 <div class="rp-main"><div class="rp-toolbar"><button id="rp-save-template" disabled title="Built-in templates are read-only">Save template</button><button id="rp-save-as" data-rp-deferred="Save as new template">Save as new template</button><span class="rp-spacer"></span><button id="rp-excel" data-rp-deferred="Export excel file">Export excel file</button><button id="rp-pdf" data-rp-deferred="Export pdf file">Export pdf file</button><button id="rp-print" data-rp-deferred="Printing">Printing</button></div><div class="rp-scope"><span>All nesting results · Read-only</span><span id="rp-template-label">Simple template</span></div><div class="rp-preview-tab">Print preview</div><div id="rp-preview" class="rp-preview" tabindex="0" aria-label="Scrollable report preview"></div></div></div><footer id="rp-status" class="rp-status" role="status"></footer></section>
 <dialog id="rp-notice" aria-labelledby="rp-notice-title"><h2 id="rp-notice-title"></h2><p id="rp-notice-reason"></p><footer><button id="rp-notice-close">OK</button></footer></dialog><output id="rp-proof" hidden>No report round-trip yet</output>`);
const table=(headers,rows,cls='')=>`<table class="${cls}"><thead><tr>${headers.map((x,i)=>`<th class="${i===0?'rp-number':''}">${x}</th>`).join('')}</tr></thead><tbody>${rows.map(row=>'<tr>'+row.map(x=>'<td>'+x+'</td>').join('')+'</tr>').join('')}</tbody></table>`;
const label=(section,text='')=>`<div class="rp-group-label"><span class="rp-section-icon"></span><span>Section: ${esc(section)}</span><span>${text}</span></div>`;
const stockHeads=['Nesting result','Count','Part count of<br>single tube','Tube length<br>(mm)','Remnant length<br>(mm)'];
function paper(x){
 const partInfo=x.groups.map(g=>label(g.section,`Part type: ${g.parts.length}　Total part count: ${g.parts.reduce((a,p)=>a+p.placed,0)}`)+table(['Number','Part name','<span title="Placed / requested">Count</span>','Part length (mm)'],g.parts.map(p=>[esc(p.id+1),esc(p.name),`${p.placed}/${p.demand}`,fmt(p.length)]),'rp-parts')).join('');
 const tubeInfo=x.groups.map(g=>{const rows=[];for(const r of g.rows){const same=rows.find(v=>v.length===r.length);if(same)same.count+=r.repeats;else rows.push({length:r.length,count:r.repeats});}return label(g.section)+table(['Number','Tube count (used)','Tube length (mm)','Cut distance (mm)'],rows.map((r,i)=>[i+1,r.count,fmt(r.length),na]),'rp-tubes');}).join('');
 const summary=x.groups.map(g=>label(g.section,`Tube count: ${g.stockCount}　Price: Not available`)+table([...stockHeads,'Utilization','Contour<br>count','Cutting length<br>(mm)','Price'],g.rows.map(r=>[esc(r.name),r.repeats,r.partCount,fmt(r.length),fmt(r.remnant),fmt(r.utilization)+'%',na,na,na]),'rp-summary')).join('');
 const list=x.groups.map(g=>label(g.section,`Total part count: ${g.parts.reduce((a,p)=>a+p.placed,0)}　Contour count: Not available　Cutting length: Not available　Price: Not available`)+g.rows.map(r=>`<div class="rp-stock">${table(stockHeads,[[esc(r.name),r.repeats,r.partCount,fmt(r.length),fmt(r.remnant)]],'rp-result')}${table(['Number','Part name','Count<br>stock repeats','Same-part count<br>of single tube','Part length (mm)','Thumbnail'],r.sourceCounts.map(({id,count},i)=>{const p=x.parts.find(p=>p.id===id);return [i+1,esc(p.name),r.repeats,count,fmt(p.length),'<span class="rp-thumb" aria-label="Schematic tube thumbnail"></span>'];}),'rp-list')}</div>`).join('')).join('');
 return `<article class="rp-paper"><h1>Nest report</h1><div class="rp-rule">Nest report</div><section id="rp-part-section"><h2>Part info:</h2>${partInfo}</section><section id="rp-tube-section"><h2>Tube info:</h2>${tubeInfo}</section>${template==='detailed'?`<section id="rp-summary-section"><h2>Nest summary:</h2>${summary}</section>`:''}<section id="rp-list-section"><h2>Nest list:</h2>${list}</section><section id="rp-totals-section" class="rp-totals"><h2>Totals</h2><dl><dt>Placed parts</dt><dd id="rp-placed-total">${x.partCount}</dd><dt>Stocks used</dt><dd id="rp-stock-total">${x.stockCount}</dd><dt>Total stock length (mm)</dt><dd>${fmt(x.stockLength)}</dd><dt>Used span including gaps (mm)</dt><dd id="rp-span-total">${fmt(x.span)}</dd><dt>Remnant including reserved tail (mm)</dt><dd>${fmt(x.remnant)}</dd><dt>Weighted utilization</dt><dd>${fmt(x.utilization)}%</dd></dl>${table(['Part name','Requested','Placed','Unplaced','Overplaced'],x.parts.map(p=>[esc(p.name)+' · L'+fmt(p.length),p.demand,p.placed,p.unplaced,p.overplaced]))}<p class="rp-note">${x.parts.some(p=>p.overplaced)?'Some placed counts exceed requested demand. ':''}Span includes inter-part gaps. Remnant includes reserved tail. Quantities and lengths are available; cutting geometry, prices and output are not available in this version.</p></section></article>`;
}
function render(){
 const x=M.aggregate(snapshot);$('#rp-simple').setAttribute('aria-selected',template==='simple');$('#rp-detailed').setAttribute('aria-selected',template==='detailed');$('#rp-template-label').textContent=template==='simple'?'Simple template':'Detailed template';
 $('#rp-preview').innerHTML=x.status==='ready'?paper(x):`<article class="rp-unavailable"><h2>${x.status==='stale'?'Report unavailable — stale results':x.status==='empty'?'No nesting report available':'Report data unavailable'}</h2><p>${esc(x.reason)}</p><p>Close this window to return to the workspace. No data has changed.</p></article>`;
 $('#rp-status').textContent=x.status==='ready'?`${x.stockCount} stocks · ${x.partCount} placed parts · All results${q.has('fixture')?' · Review fixture: '+q.get('fixture'):''}`:x.reason;
 $('#rp-preview').scrollTop=0;$('#rp-preview').scrollLeft=0;
}
function openReport(){
 const f=RPWorkspace.snapshot();if(f.busy)return;lastFocus=document.activeElement;before=RPWorkspace.fingerprint();snapshot=f;template='simple';render();$('#app').inert=true;$('#rp-window').hidden=false;$('#rp-simple').focus();
}
function closeReport(){
 $('#rp-window').hidden=true;$('#app').inert=false;const same=before===RPWorkspace.fingerprint();$('#rp-proof').textContent=same?'UNCHANGED: report open/navigation/close preserved workspace':'FAIL: workspace mutated';$('#status').textContent=same?'Report closed · workspace unchanged':'Report closed · workspace changed unexpectedly';lastFocus?.focus();
}
function deferred(action){
 const reasons={
  'Quotation config':'Pricing is not available in Reports V1. Currency, unit prices and quotation calculations require a separate scope. No prices were changed.',
  'Import template':'Custom template import is not available in Reports V1. Built-in Simple and Detailed templates remain available.',
  'Export template':'Template file export is not available in Reports V1. No file has been created.',
  'Save as new template':'Custom template editing and saving are not available in Reports V1. Built-in templates are read-only.',
  'Export excel file':'Excel report output is not available in Reports V1. This preview creates no workbook.',
  'Export pdf file':'PDF report output is not available in Reports V1. This preview creates no PDF file.',
  'Printing':'Printing is not available in Reports V1. No print job has been sent.'
 };
 $('#rp-notice-title').textContent=action;$('#rp-notice-reason').textContent=reasons[action];$('#rp-notice').showModal();
}
$('#rp-close').onclick=closeReport;$('#rp-simple').onclick=()=>{template='simple';render();};$('#rp-detailed').onclick=()=>{template='detailed';render();};
for(const el of document.querySelectorAll('[data-rp-deferred]'))el.onclick=()=>deferred(el.dataset.rpDeferred);
$('#rp-notice-close').onclick=()=>$('#rp-notice').close();$('#rp-notice').oncancel=e=>{e.preventDefault();$('#rp-notice').close();};
document.addEventListener('keydown',e=>{
 if($('#rp-window').hidden)return;
 if(e.key==='Escape'&&!$('#rp-notice').open){e.preventDefault();e.stopImmediatePropagation();closeReport();}
 if(e.key==='Tab'&&!$('#rp-notice').open){const items=[...$('#rp-window').querySelectorAll('button:not(:disabled),[tabindex="0"]')].filter(x=>x.getClientRects().length);if(e.shiftKey&&document.activeElement===items[0]){e.preventDefault();items.at(-1).focus();}else if(!e.shiftKey&&document.activeElement===items.at(-1)){e.preventDefault();items[0].focus();}}
},true);
$('#tool-file').addEventListener('click',()=>{
 if(RPWorkspace.snapshot().busy||!$('#menu-dialog').open)return;
 $('#menu-content').insertAdjacentHTML('beforeend','<button id="file-report">Nesting report</button><button id="file-quotation">Quotation config para</button>');
 $('#file-report').onclick=()=>{$('#menu-dialog').close();openReport();};
 $('#file-quotation').onclick=()=>{$('#menu-dialog').close();openReport();deferred('Quotation config');};
});
const fixture=q.get('fixture');if(['native','shared','repeats','weighted','empty','stale','no-current','checked'].includes(fixture))RPWorkspace.seed(M.fixture(fixture));
const state=q.get('report');
if(state&&state!=='workspace'&&state!=='file-menu'){
 openReport();if(state.startsWith('detailed')){template='detailed';render();}
 const anchor=state.includes('summary')?'summary':state.includes('list')?'list':state.includes('totals')?'totals':null;
 if(anchor||state.endsWith('-right'))requestAnimationFrame(()=>{const el=anchor?$('#rp-'+anchor+'-section'):null,box=$('#rp-preview');if(el)box.scrollTop=el.offsetTop-box.offsetTop-16;if(state.endsWith('-right'))box.scrollLeft=box.scrollWidth-box.clientWidth;});
 if(state==='quotation')deferred('Quotation config');
 if(state==='output')deferred('Export pdf file');
}
if(state==='file-menu')$('#tool-file').click();
})();
