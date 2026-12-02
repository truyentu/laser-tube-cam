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
