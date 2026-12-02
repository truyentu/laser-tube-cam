(() => {
  'use strict';
  const $=id=>document.getElementById(id);
  let part=null, selected=[], activeLayer=1, log=[], returnTo=null;
  const sample=()=>({name:'Circle D100',diameter:100,thickness:2,length:100,quantity:1,leftAxis:'Z',rightAxis:'Z',leftAngle:0,rightAngle:0});
  const closeMenus=()=>document.querySelectorAll('menu').forEach(m=>m.hidden=true);
  const closeDialogs=()=>document.querySelectorAll('dialog[open]').forEach(d=>d.close());
  const addLog=text=>{log.push(text);log=log.slice(-10);$('activity-log').replaceChildren(...log.map((t,i)=>{const e=document.createElement('span');e.className='log-line';e.textContent=`[preview ${i+1}] ${t}`;return e;}));};
  function showMenu(id,button){const open=!$(id).hidden;closeMenus();if(open)return;const r=button.getBoundingClientRect();$(id).hidden=false;$(id).style.left=Math.min(r.left,innerWidth-240)+'px';$(id).style.top=(r.bottom+1)+'px';}
  function notify(title,message,next=null){returnTo=next;closeMenus();closeDialogs();$('info-title').textContent=title;$('info-message').textContent=message;$('info-dialog').showModal();}
  function render(){
    const loaded=!!part;
    $('empty-library').hidden=loaded;$('part-library').hidden=!loaded;
    for(const id of ['tube-scene','part-overlay','fixture-label','viewport-hint'])$(id).toggleAttribute('hidden',!loaded);
    $('selection-badge').hidden=!selected.length;$('selection-badge').textContent=selected.length+' contour(s) selected';
    $('selection-status').textContent=loaded?(selected.length?selected.length+' selected':'1 current part · no contour selection'):'No part';
    $('status-text').textContent=loaded?'Part preview':'Ready';$('layer-status').textContent='Layer '+activeLayer;
    $('document-title').textContent='Laser Tube CAM — '+(loaded?part.name:'Untitled');
    for(const b of document.querySelectorAll('[data-requires]'))b.disabled=b.dataset.requires==='part'?!loaded:b.dataset.requires==='contour'?!selected.length:true;
    for(const id of ['start','end']){$('contour-'+id).classList.toggle('selected',selected.includes(id));$('label-'+id).classList.toggle('selected',selected.includes(id));}
    if(part){
      $('profile-heading').textContent=`Circle D${part.diameter} · thickness ${part.thickness} mm`;
      $('part-name-button').textContent=part.name;$('part-spec').textContent=`Ø${part.diameter} × ${part.thickness} · L ${part.length} mm`;
      $('requested-quantity').value=part.quantity;$('library-summary').textContent=`1 part type · ${part.quantity} requested · not nested`;
      $('viewport-part-name').textContent=part.name;$('viewport-spec').textContent=`Outside Ø${part.diameter} · Wall ${part.thickness} · Length ${part.length} mm`;
    }
  }
  function resetWizard(){
    for(const [id,value] of Object.entries({'outside-diameter':100,'part-length':100,'wall-thickness':2,'left-x-angle':0,'left-z-angle':0,'right-x-angle':0,'right-z-angle':0}))$(id).value=value;
    $('left-z-axis').checked=$('right-z-axis').checked=true;updateAxes();clearErrors();
  }
  function updateAxes(){for(const side of ['left','right'])for(const axis of ['x','z'])$(side+'-'+axis+'-angle').disabled=!$(side+'-'+axis+'-axis').checked;}
  function clearErrors(){for(const id of ['diameter-error','parameter-error'])$(id).hidden=true;document.querySelectorAll('[aria-invalid]').forEach(e=>e.removeAttribute('aria-invalid'));}
  function openChooser(reset=true){closeMenus();closeDialogs();if(reset)resetWizard();$('standard-dialog').showModal();}
  function diameter(){closeDialogs();clearErrors();$('diameter-dialog').showModal();}
  function parameters(){closeDialogs();clearErrors();updateAxes();$('parameters-dialog').showModal();}
  function cancelWizard(){closeDialogs();clearErrors();render();}
  function error(id,message,input){$(id).textContent='Proposed validation: '+message;$(id).hidden=false;$(input).setAttribute('aria-invalid','true');}
  function selectContour(id){if(!part)return;selected=selected.includes(id)?[]:[id];render();}
  function setState(state){
    closeMenus();closeDialogs();part=['loaded','selected','add-menu'].includes(state)?sample():null;selected=state==='selected'?['start']:[];activeLayer=1;log=[];returnTo=null;
    $('activity-log').replaceChildren();$('part-check').checked=false;$('quantity-error').hidden=true;$('viewport').classList.remove('front-view');
    for(const id of ['toggle-labels','toggle-starts','toggle-axes'])$(id).checked=true;
    for(const id of ['contour-labels','start-markers'])$(id).removeAttribute('hidden');document.querySelector('.axis').removeAttribute('hidden');
    document.querySelectorAll('.layer-color').forEach(b=>b.classList.toggle('active',b.id==='layer-1'));
    resetWizard();render();if(part)addLog('Sample part loaded. Nesting has not been run.');
    if(state==='chooser')openChooser();
    if(['diameter','diameter-error'].includes(state))diameter();
    if(state==='diameter-error'){$('outside-diameter').value='0';$('diameter-form').requestSubmit();}
    if(['parameters','parameter-error'].includes(state))parameters();
    if(state==='parameter-error'){$('wall-thickness').value='50';$('parameters-form').requestSubmit();}
    if(state==='add-menu')showMenu('add-parts-menu',$('add-menu'));
  }
  $('entry-standard').onclick=()=>openChooser();$('menu-standard').onclick=()=>openChooser();
  $('add-menu').onclick=()=>showMenu('add-parts-menu',$('add-menu'));
  $('profile-circle').onclick=diameter;
  for(const b of document.querySelectorAll('[data-profile]'))b.onclick=()=>notify(b.dataset.profile,'This profile is visible in the source chooser. Its parameter branch is outside this Circle review.','chooser');
  $('chooser-cancel').onclick=cancelWizard;$('diameter-cancel').onclick=$('parameters-cancel').onclick=cancelWizard;
  $('diameter-back').onclick=()=>openChooser(false);$('parameters-back').onclick=diameter;
  for(const side of ['left','right'])for(const axis of ['x','z'])$(side+'-'+axis+'-axis').onchange=updateAxes;
  $('diameter-form').onsubmit=e=>{e.preventDefault();clearErrors();const v=Number($('outside-diameter').value);if(!Number.isFinite(v)||v<=0){error('diameter-error','Diameter must be greater than 0 mm.','outside-diameter');return;}parameters();};
  $('parameters-form').onsubmit=e=>{
    e.preventDefault();clearErrors();const diameterValue=Number($('outside-diameter').value),length=Number($('part-length').value),thickness=Number($('wall-thickness').value);
    if(!Number.isFinite(diameterValue)||diameterValue<=0){diameter();error('diameter-error','Diameter must be greater than 0 mm.','outside-diameter');return;}
    if(!Number.isFinite(length)||length<=0){error('parameter-error','Length must be greater than 0 mm.','part-length');return;}
    if(!Number.isFinite(thickness)||thickness<=0||thickness>=diameterValue/2){error('parameter-error','Wall thickness must be greater than 0 and less than half the diameter.','wall-thickness');return;}
    const ends={};for(const side of ['left','right']){const axis=document.querySelector(`input[name="${side}-axis"]:checked`).value;const id=side+'-'+axis.toLowerCase()+'-angle',angle=Number($(id).value);if(!Number.isFinite(angle)||$(id).value.trim()===''||Math.abs(angle)>=90){error('parameter-error','End angle must be between -90° and 90° (exclusive).',id);return;}ends[side+'Axis']=axis;ends[side+'Angle']=angle;}
    if(part){notify('Single-part review','This demo keeps one part. Your existing part and selection are preserved. Use File → New preview to test creation again.');return;}
    part={name:'Circle D'+diameterValue,diameter:diameterValue,length,thickness,quantity:1,...ends};selected=[];log=[];$('part-check').checked=false;closeDialogs();render();addLog('Standard part created in preview: '+part.name+'.');addLog('Two schematic end contours. Nesting has not been run.');
  };
  $('requested-quantity').onchange=()=>{if(!part)return;const q=Number($('requested-quantity').value);if(!Number.isInteger(q)||q<1||q>9999){$('quantity-error').textContent='Proposed validation: enter a whole quantity from 1 to 9999.';$('quantity-error').hidden=false;$('requested-quantity').value=part.quantity;return;}$('quantity-error').hidden=true;part.quantity=q;render();addLog('Requested part quantity: '+q+'. Nesting unchanged.');};
  $('part-thumbnail').onclick=$('part-name-button').onclick=()=>render();$('part-check').onchange=render;
  $('library-select').onclick=()=>{if(part)$('part-check').checked=!$('part-check').checked;};
  for(const id of ['start','end']){$('contour-'+id).onclick=()=>selectContour(id);$('contour-'+id).onkeydown=e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();selectContour(id);}};$('select-'+id+'-contour').onclick=()=>selectContour(id);}
  $('viewport').onclick=e=>{if(part&&!e.target.closest('.contour,.svg-contour-button')){selected=[];render();}};
  for(const [button,menu] of [['review-states','review-menu'],['tool-select','select-menu'],['tool-display','display-menu'],['tool-view','view-menu'],['tool-file','file-menu']])$(button).onclick=()=>showMenu(menu,$(button));
  $('select-all').onclick=()=>{if(part)selected=['start','end'];closeMenus();render();};$('clear-selection').onclick=()=>{selected=[];closeMenus();render();};
  $('toggle-labels').onchange=()=>$('contour-labels').toggleAttribute('hidden',!$('toggle-labels').checked);
  $('toggle-starts').onchange=()=>$('start-markers').toggleAttribute('hidden',!$('toggle-starts').checked);
  $('toggle-axes').onchange=()=>document.querySelector('.axis').toggleAttribute('hidden',!$('toggle-axes').checked);
  $('view-isometric').onclick=$('fit-view').onclick=()=>{$('viewport').classList.remove('front-view');closeMenus();};$('view-front').onclick=()=>{$('viewport').classList.add('front-view');closeMenus();};
  for(let i=1;i<=10;i++)$('layer-'+i).onclick=()=>{activeLayer=i;document.querySelectorAll('.layer-color').forEach(b=>b.classList.toggle('active',b.id==='layer-'+i));render();};
  document.querySelectorAll('[data-state]').forEach(b=>b.onclick=()=>setState(b.dataset.state));
  for(const id of ['import','wrap','draw','railing','quick','stair'])for(const prefix of ['entry-','menu-'])$(prefix+id).onclick=()=>notify($(prefix+id).textContent.trim(),'This branch is outside the Circle review. No file or part was changed.');
  for(const b of document.querySelectorAll('.ribbon-button,.ribbon-small'))if(!b.onclick)b.onclick=()=>notify(b.textContent.trim(),'This tool is outside B01. The current part, selection and quantity are preserved.');
  $('new-project').onclick=()=>{closeMenus();if(part)$('new-dialog').showModal();else setState('empty');};$('new-cancel').onclick=()=>$('new-dialog').close();$('new-confirm').onclick=()=>setState('empty');
  function closeInfo(){closeDialogs();if(returnTo==='chooser'){returnTo=null;openChooser(false);}}
  $('info-ok').onclick=closeInfo;
  for(const b of document.querySelectorAll('[data-close]'))b.onclick=()=>{if(b.dataset.close==='info')closeInfo();else if(b.dataset.close==='new')$('new-dialog').close();else cancelWizard();};
  $('info-dialog').addEventListener('cancel',e=>{e.preventDefault();closeInfo();});
  for(const id of ['standard','diameter','parameters'])$(id+'-dialog').addEventListener('cancel',e=>{e.preventDefault();cancelWizard();});
  document.addEventListener('click',e=>{if(!e.target.closest('menu,.ribbon-button,#review-states,#add-menu'))closeMenus();});
  document.addEventListener('keydown',e=>{if(e.key==='Escape')closeMenus();});
  window.tubeReview={setState,getState:()=>({part:part?{...part}:null,selected:[...selected],activeLayer,dialog:document.querySelector('dialog[open]')?.id||null,fixture:true})};
  const state=new URLSearchParams(location.search).get('state')||'empty';setState(['empty','chooser','diameter','diameter-error','parameters','parameter-error','loaded','selected','add-menu'].includes(state)?state:'empty');
})();
