/* UI demonstration only. View-only fixture state; no product engine/disk. */
(()=>{'use strict';
const $=id=>document.getElementById(id), api=window.ViewFixture;
const colors=['#00ff00','#ffff00','#0000ff','#8383ff','#00ffff','#ff00ff','#ff0000','#ff7f38'];
const label=['Rendering mode','Serial number','Path starting','Normal vector','Display processing path','Travel path','Section','Origin display coordinate system','Highlight unclosed graphic','Highlight lead','Display layout part information','Adapt to the window','Modify theme','Select language'];
const keys=['showBody','showSerial','showStarts','normal','processing','travel','section','showAxes','unclosed','highlightLead','layout'];
const extra={normal:false,processing:false,travel:false,section:false,unclosed:false,highlightLead:false,layout:false,theme:'Light color'};
let measuring=false,points=[],lastMeasurement=null,advancedToken=null;
let contextStamp=JSON.stringify([api.snapshot().context,api.snapshot().generation]);
const msg=t=>{$('message').textContent=t;};
function clearMenus(){document.querySelectorAll('.view-menu').forEach(n=>n.remove());}
function closeAdvanced(){document.querySelector('.view-advanced')?.remove();advancedToken=null;}
function menu(id,x,y,w){const n=document.createElement('div');n.className='view-menu';n.id=id;n.setAttribute('role','menu');Object.assign(n.style,{left:x+'px',top:y+'px',width:w+'px'});document.body.append(n);return n;}
function item(n,id,text,fn,{checked=null,disabled=false,arrow=false,color=null}={}){const b=document.createElement('button');b.id=id;b.type='button';b.disabled=disabled;b.setAttribute('role',checked===null?'menuitem':'menuitemcheckbox');if(checked!==null)b.setAttribute('aria-checked',String(checked));b.innerHTML=`<span class="tick">${color?`<i style="background:${color}"></i>`:checked?'✓':''}</span><span>${text}</span>${arrow?'<span class="arrow">›</span>':''}`;b.onclick=fn;n.append(b);return b;}
function select(ids,text){api.select(ids);clearMenus();msg(text+' · selection only');}
function showSelect(){clearMenus();const n=menu('view-select-menu',8,108,206),all=api.contours().map(c=>c.id),cur=api.snapshot().selected;
item(n,'select-all','Select all',()=>select(all,'All current contours'));
item(n,'select-reverse','Reverse',()=>select(all.filter(id=>!cur.includes(id)),'Reverse'));
item(n,'select-none','Deselect',()=>select([],'Deselect'));
['up','bottom','left','right'].forEach(face=>item(n,'select-'+face,`Select graphic (${face})`,()=>select([],`No whole contour lies on the ${face} plane in this round fixture`)));
[['cutoff','Select all cutting line'],['pseudo','Select pseudo-cutting line'],['hole','Select all hole']].forEach(([kind,text])=>item(n,'select-'+kind,text,()=>select(api.contours().filter(c=>c.kind===kind).map(c=>c.id),text),{disabled:kind==='pseudo'}));
item(n,'select-layer','Select layer',showLayers,{arrow:true});
item(n,'select-similar','Selecting similar graphic',()=>{}, {disabled:true});
item(n,'select-advanced','Advanced',showAdvanced);}
function showLayers(){document.querySelectorAll('.view-submenu').forEach(n=>n.remove());const n=menu('view-layer-menu',214,348,126);n.classList.add('view-submenu');colors.forEach((c,i)=>item(n,'select-layer-'+(i+1),'Layer '+(i+1),()=>select(api.contours().filter(x=>x.layer===i+1).map(x=>x.id),'Layer '+(i+1)),{color:c}));}
function showDisplay(){clearMenus();const n=menu('view-display-menu',56,108,254),s=api.snapshot();label.forEach((text,i)=>{
if(i<11){const k=keys[i];item(n,'display-'+k,text,()=>{if(['showBody','showSerial','showStarts','showAxes'].includes(k))api.preference(k,!api.snapshot()[k]);else extra[k]=!extra[k];decorate();clearMenus();msg(text+' · view only');},{checked:s[k]??extra[k],disabled:k==='layout'&&s.context!=='result'||['processing','travel','highlightLead'].includes(k)&&(!s.valid||s.context!=='part')||['normal','section','unclosed'].includes(k)&&s.context==='empty'});}
else if(i===11)item(n,'display-fit',text,()=>{clearMenus();msg('Fit current context · camera orientation retained (fixture scale unchanged)');});
else if(i===12)item(n,'display-theme',text,showTheme,{arrow:true});else item(n,'display-language',text,showLanguage,{arrow:true});});}
function showTheme(){document.querySelectorAll('.view-submenu').forEach(n=>n.remove());const n=menu('view-theme-menu',310,395,132);n.classList.add('view-submenu');['Light color','Dark color'].forEach(t=>item(n,'theme-'+t.split(' ')[0].toLowerCase(),t,()=>{extra.theme=t;document.body.classList.toggle('view-dark',t==='Dark color');clearMenus();msg(t+' · local review preference');},{checked:extra.theme===t}));}
function showLanguage(){document.querySelectorAll('.view-submenu').forEach(n=>n.remove());const n=menu('view-language-menu',310,420,195);n.classList.add('view-submenu');item(n,'language-english','English (en-US)',()=>{clearMenus();msg('English retained');},{checked:true});item(n,'language-other','Other languages unavailable',()=>{},{disabled:true});}
function showView(){clearMenus();const n=menu('view-camera-menu',103,108,144);['Front','Rear','Left','Right','Top','Bottom','Full'].forEach(t=>item(n,'camera-'+t.toLowerCase(),t+' view',()=>{api.preference('camera',t.toLowerCase());clearMenus();decorate();msg(t+' view · illustrative normalized X-axis camera');}));}
function token(){const s=api.snapshot();return JSON.stringify([s.context,s.generation,s.contentRevision,s.craftRevision]);}
function showAdvanced(){clearMenus();closeAdvanced();advancedToken=token();const n=document.createElement('section');n.className='view-advanced';n.id='view-advanced';n.setAttribute('role','dialog');n.setAttribute('aria-label','Advanced');n.innerHTML=`<header>Advanced<button id="advanced-close" aria-label="Close Advanced">×</button></header><h3>Advanced</h3><p class="intro">Select graphics meeting multi conditions</p><fieldset class="types"><legend>Type</legend><label><input id="type-cutoff" type="checkbox">Cutoff line</label><label title="No pseudo-cutoff producer"><input id="type-pseudo" type="checkbox" disabled>Pseudo cutting</label><label><input id="type-hole" type="checkbox">Surface hole</label></fieldset><fieldset><legend>Layer</legend><div class="layer-grid">${colors.map((c,i)=>`<label title="Layer ${i+1}"><input type="checkbox" id="filter-layer-${i+1}"><i style="background:${c}"></i></label>`).join('')}</div></fieldset><fieldset class="ranges"><legend>Size range · contour length (target)</legend>${[['small','Smaller than min contour'],['large','Larger than max contour'],['between','Between min and max contour'],['all','All size']].map(([v,t])=>`<label><input type="radio" name="range" value="${v}" ${v==='small'?'checked':''}>${t}</label>`).join('')}<label>Min contour value<input id="filter-min" type="number" value="1" step="any"> mm</label><label>Max contour value<input id="filter-max" type="number" value="100" step="any"> mm</label></fieldset><fieldset class="other"><legend>Other</legend><label><input type="radio" name="selection-mode" value="keep">Keep last selected result</label><label><input type="radio" name="selection-mode" value="clear" checked>Clear last selected result</label></fieldset><p id="advanced-match" class="match">Types OR · Layers OR · groups AND. Empty group = any.</p><p class="error" id="advanced-error" role="alert" hidden></p><footer><button id="advanced-confirm">Confirm</button><button id="advanced-cancel">Cancel</button></footer>`;document.body.append(n);
$('advanced-close').onclick=$('advanced-cancel').onclick=()=>{closeAdvanced();msg('Advanced Cancel · selection and document retained');};
$('advanced-confirm').onclick=()=>{const min=Number($('filter-min').value),max=Number($('filter-max').value),range=n.querySelector('[name=range]:checked').value;
const reject=t=>{$('advanced-error').hidden=false;$('advanced-error').textContent=t;};if(advancedToken!==token())return reject('Context changed — reopen Advanced');
if(!$('filter-min').value||!$('filter-max').value||!Number.isFinite(min)||!Number.isFinite(max)||min<0||max<min)return reject('Use finite lengths: 0 ≤ min ≤ max');
const kinds=[['cutoff','type-cutoff'],['hole','type-hole']].filter(([,id])=>$(id).checked).map(([k])=>k),layers=colors.map((_,i)=>i+1).filter(i=>$('filter-layer-'+i).checked);
const ids=api.contours().filter(c=>{const len=c.kind==='cutoff'?2*Math.PI*25:0;return (!kinds.length||kinds.includes(c.kind))&&(!layers.length||layers.includes(c.layer))&&(range==='all'||range==='small'&&len<min||range==='large'&&len>max||range==='between'&&len>=min&&len<=max);}).map(c=>c.id);
const keep=n.querySelector('[name=selection-mode]:checked').value==='keep';select([...new Set([...(keep?api.snapshot().selected:[]),...ids])],ids.length+' matched');closeAdvanced();};}
function cancelMeasure(){measuring=false;points=[];lastMeasurement=null;decorate();msg('Cancel measurement · selection and project retained');}
function beginMeasure(){clearMenus();closeAdvanced();measuring=true;points=[];lastMeasurement=null;decorate();msg('Measure · pick two model points (fixture P1/P2)');}
function measurePick(i){if(!measuring)return;points.push([[0,25,0],[200,25,0]][i]);if(points.length===2){const d=points[1].map((v,i)=>v-points[0][i]);lastMeasurement={start:points[0],end:points[1],delta:d,distance:Math.hypot(...d)};measuring=false;$('event-log').innerHTML+=`<p>Measure fixture · Start (${points[0]}); End (${points[1]})</p><p>Interval: ${lastMeasurement.distance.toFixed(4)} mm · ΔX ${d[0]}, ΔY ${d[1]}, ΔZ ${d[2]}</p>`;msg('Measurement complete · view only');}decorate();}
function decorate(){
$('view-overlay')?.remove();$('view-measure-note')?.remove();$('view-measure-tooltip')?.remove();
if(api.snapshot().context==='empty')return;
const svg=$('tube-scene'),g=document.createElementNS('http://www.w3.org/2000/svg','g');g.id='view-overlay';let shapes='';
if(extra.normal)shapes+='<path class="view-normal" d="M240 320v-65m0 0l-5 9m5-9l5 9"/>';
if(extra.processing)shapes+='<path class="view-processing" d="M253 294l8-14 7 9"/>';
if(extra.travel)shapes+='<path class="view-travel" d="M250 320L730 160"/>';
if(extra.section)shapes+='<ellipse cx="260" cy="320" rx="18" ry="42" fill="none" stroke="#ffe33e"/>';
if(extra.unclosed)shapes+='<path class="view-open" d="M430 300l25-20"/>';
if(extra.highlightLead)document.querySelectorAll('.cv-lead').forEach(n=>n.style.stroke='#ff3e3e');
if(measuring||points.length){const qs=[[0,0],[200,0]].map(q=>api.project(q));qs.forEach((p,i)=>shapes+=`<circle class="view-pick" id="measure-p${i+1}" cx="${p[0]}" cy="${p[1]}" r="7"/><text class="view-annotation" x="${p[0]+12}" y="${p[1]}">P${i+1}</text>`);if(points.length===2)shapes+=`<path class="view-measure-line" d="M${qs[0]}L${qs[1]}"/>`;}
g.innerHTML=shapes;svg.append(g);g.querySelectorAll('.view-pick').forEach((b,i)=>b.onclick=ev=>{ev.stopPropagation();measurePick(i);});
if(measuring){const note=document.createElement('div');note.id='view-measure-note';note.textContent=points.length?'Pick end point · Escape cancels':'Pick starting point · Escape cancels';$('viewport').append(note);}
if(points.length){const tip=document.createElement('div');tip.id='view-measure-tooltip';tip.textContent=`Starting point: (${points[0]})\nEnd point: (${points.at(-1)})\nInterval: ${lastMeasurement?.distance.toFixed(4)||'0'} mm\nΔX: ${lastMeasurement?.delta[0]||0}; ΔY: 0; ΔZ: 0\nFixture values · no product geometry picking`;$('viewport').append(tip);}
}
$('tool-select').onclick=showSelect;$('tool-display').onclick=showDisplay;$('tool-view').onclick=showView;$('tool-measure').disabled=false;$('tool-measure').onclick=beginMeasure;
window.addEventListener('view-fixture-render',()=>{const now=JSON.stringify([api.snapshot().context,api.snapshot().generation]);if(now!==contextStamp){measuring=false;points=[];lastMeasurement=null;contextStamp=now;}if(advancedToken&&advancedToken!==token()){$('advanced-error').hidden=false;$('advanced-error').textContent='Context changed — reopen Advanced';}decorate();});
document.addEventListener('keydown',e=>{if(e.key==='Escape'){clearMenus();closeAdvanced();if(measuring||points.length)cancelMeasure();}});
document.addEventListener('pointerdown',e=>{if(!e.target.closest('.view-menu,#ribbon'))clearMenus();});
svgContext();function svgContext(){$('viewport').addEventListener('contextmenu',e=>{e.preventDefault();if(measuring||points.length){cancelMeasure();return;}clearMenus();const n=menu('view-context-menu',Math.min(e.clientX,1140),Math.min(e.clientY,650),190);item(n,'context-zoom','Zoom ›',()=>{const z=menu('view-zoom-menu',Math.max(0,parseInt(n.style.left)-120),parseInt(n.style.top),120);item(z,'context-fit','View all',()=>{clearMenus();msg('View all · fit current context, orientation retained');});});});}
window.ViewReview={showSelect,showDisplay,showView,showAdvanced,beginMeasure,cancelMeasure,measurePick,snapshot:()=>({fixture:api.snapshot(),preferences:{...extra},measuring,points:structuredClone(points),lastMeasurement:structuredClone(lastMeasurement)})};
const state=new URLSearchParams(location.search).get('state')||'workspace';
if(state==='select')showSelect();if(state==='layer'){showSelect();showLayers();}if(state==='advanced')showAdvanced();if(state==='invalid'){showAdvanced();$('filter-min').value='150';$('filter-max').value='100';$('advanced-confirm').click();}
if(state==='display')showDisplay();if(state==='theme'){showDisplay();showTheme();}if(state==='language'){showDisplay();showLanguage();}if(state==='view')showView();
if(state==='front')api.preference('camera','front');if(state==='measure-ready')beginMeasure();if(state==='measure-first'){beginMeasure();measurePick(0);}if(state==='measure-result'){beginMeasure();measurePick(0);measurePick(1);}if(state==='empty'){window.CVReview.context('empty');['tool-select','tool-view','tool-measure'].forEach(id=>$(id).disabled=true);showDisplay();}
document.documentElement.dataset.viewReady='true';
})();
