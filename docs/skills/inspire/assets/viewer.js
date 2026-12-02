(() => {
  'use strict';
  const {mode,data,meta}=JSON.parse(document.getElementById('inspire-data').textContent);
  const $=id=>document.getElementById(id),make=(tag,text)=>{const node=document.createElement(tag);if(text!==undefined)node.textContent=text;return node};
  const variants=data.variants||[],fields=['page','language','profile','state'],labels={page:'Trang',language:'Ngôn ngữ',profile:'Cấu hình',state:'Trạng thái'};
  let current=variants.find(v=>v.id===new URLSearchParams(location.search).get('variant'))||variants[0],selectedFunction=null,display='image';
  const value=(v,key)=>String(v[key]??(key==='page'?data.screen_id:'—'));
  const text=x=>typeof x==='string'?x:JSON.stringify(x,null,2);
  document.title=(mode==='approved'?'Approved · ':'Review · ')+(data.title||data.screen_id);
  $('title').textContent=data.title||data.screen_id;
  $('kind').textContent=mode==='approved'?'Approved package · '+meta.baseline_id:'Draft review · '+data.screen_id;
  $('scope').textContent=mode==='approved'?`UI: ${meta.layout} · Functions: ${meta.functions} · ${meta.scope||''}`:'Nguồn và hành vi đề xuất được phân biệt trong hồ sơ. Chọn state/variant để kiểm tra.';
  $('notice').textContent=mode==='approved'?'Ảnh và quy tắc lấy từ package đã kiểm tra hash. Phạm vi duyệt không tự mở rộng sang trang con hoặc phần chưa chốt.':'Bản phác đang review. Việc mở trang hoặc chạy demo không tạo approval. Ảnh nguồn bị thiếu/che giữ nguyên giới hạn bằng chứng.';
  for(const [id,url]of [['registry-link',meta.registry],['spec-link',meta.spec]]){$(id).hidden=!url;if(url)$(id).href=url;}
  $('draft-heading').textContent=mode==='approved'?'UI đã chốt':'UI đề xuất';
  $('show-live').hidden=mode==='approved';
  function tab(name){for(const b of document.querySelectorAll('[data-tab]'))b.setAttribute('aria-selected',String(b.dataset.tab===name));for(const p of ['functions','data','navigation','open'])$(p+'-panel').hidden=p!==name;}
  for(const b of document.querySelectorAll('[data-tab]'))b.onclick=()=>tab(b.dataset.tab);
  function showFunction(id){const f=(data.functions||[]).find(f=>f.id===id);if(!f)return;selectedFunction=id;tab('functions');const target=$('function-detail');target.replaceChildren(make('h3',f.id+' · '+(f.title||f.label||f.element||'')));const dl=make('dl');
    const scope=mode==='approved'?(meta.approved_function_ids?.includes(id)?'APPROVED':meta.functions==='APPROVED'?'APPROVED':'NOT_REVIEWED'):(f.status||'PROPOSED');dl.append(make('dt','Review status'),make('dd',scope));
    for(const [key,val]of Object.entries(f))if(!['id','title','label'].includes(key)&&val!==undefined&&val!==null&&val!==''){dl.append(make('dt',key),make('dd',text(val)));}target.append(dl);
    for(const b of $('function-list').querySelectorAll('button'))b.classList.toggle('active',b.dataset.functionId===id);
  }
  function table(target,records,extra){target.replaceChildren();if(records?.length){const keys=[...new Set(records.flatMap(r=>Object.keys(r)))];const wrap=make('div');wrap.className='table-wrap';const t=make('table'),head=make('tr');for(const k of keys)head.append(make('th',k));const thead=make('thead');thead.append(head);t.append(thead);const body=make('tbody');for(const r of records){const tr=make('tr');for(const k of keys)tr.append(make('td',r[k]===undefined?'—':text(r[k])));body.append(tr);}t.append(body);wrap.append(t);target.append(wrap);}else target.append(make('p','Chưa có mục trong phạm vi này.'));if(extra)target.append(make('pre',extra));}
  table($('data-panel'),data.data||[],data.data_text);table($('navigation-panel'),data.navigation||[],data.navigation_text);
  const open=$('open-panel');for(const item of data.open_items||[])open.append(make('p',text(item)));if(!(data.open_items||[]).length)open.append(make('p','Không có mục còn mở được ghi trong dữ liệu này.'));
  function overlay(parent,rect,cls,title,id){const n=make(cls==='hotspot'?'button':'div');n.className=cls;n.title=cls==='hotspot'?id+' · '+title:title;n.style.left=rect[0]*100+'%';n.style.top=rect[1]*100+'%';n.style.width=rect[2]*100+'%';n.style.height=rect[3]*100+'%';if(cls==='hotspot'){n.type='button';n.setAttribute('aria-label',id+' · '+title);n.dataset.functionId=id;n.onclick=()=>showFunction(id);}parent.append(n);}
  function image(id,stage,anchor,url){$(stage).hidden=!url;$(id).hidden=!url;if(url){$(id).src=url;$(anchor).href=url;}else{$(id).removeAttribute('src');$(anchor).removeAttribute('href');}}
  function showMode(next){display=mode==='approved'?'image':next;const live=display==='live'&&current.draft?.html;$('live-stage').hidden=!live;$('draft-stage').hidden=Boolean(live)||!current.draft?.image;
    if(live){const vp=data.viewport||{width:1280,height:800};$('draft-frame').width=vp.width;$('draft-frame').height=vp.height;if($('draft-frame').getAttribute('src')!==current.draft.html)$('draft-frame').src=current.draft.html;}else $('draft-frame').removeAttribute('src');
    $('show-image').classList.toggle('active',!live);$('show-live').classList.toggle('active',Boolean(live));
  }
  function controls(){const root=$('variant-controls');root.replaceChildren();fields.forEach((field,index)=>{let eligible=variants.filter(v=>fields.slice(0,index).every(k=>value(v,k)===value(current,k)));const values=[...new Set(eligible.map(v=>value(v,field)))];if(values.length<2&&variants.every(v=>value(v,field)==='—'))return;const label=make('label',labels[field]),select=make('select');select.id='select-'+field;select.setAttribute('aria-label',labels[field]);for(const val of values){const option=make('option',val);option.value=val;option.selected=val===value(current,field);select.append(option);}select.onchange=()=>{const choices=eligible.filter(v=>value(v,field)===select.value);current=choices.find(v=>fields.slice(index+1).every(k=>value(v,k)===value(current,k)))||choices[0];render()};label.append(select);root.append(label);});}
  function render(){if(!current)return;controls();const source=current.source||{},draft=current.draft||{};$('source-label').textContent=source.label||'Nguồn chưa xác định';$('source-note').textContent=source.note||source.evidence||'';
    image('source-image','source-stage','source-native',source.image);image('draft-image','draft-stage','draft-native',draft.image);
    $('source-page').hidden=!source.page;if(source.page)$('source-page').href=source.page;
    $('draft-link').hidden=mode==='approved'||!draft.html;if(draft.html&&mode!=='approved')$('draft-link').href=draft.html;
    $('show-live').disabled=!draft.html;$('show-image').disabled=!draft.image;
    $('draft-note').textContent=current.note||(!draft.image?'Chưa có ảnh render được ghi nhận cho variant này.':'Ảnh render thực tế; bấm ảnh để xem kích thước native.');
    $('source-masks').replaceChildren();for(const mask of source.occlusions||[])overlay($('source-masks'),mask.rect,'mask',mask.note||'Vùng bị che hoặc thiếu bằng chứng');
    $('hotspots').replaceChildren();for(const spot of current.hotspots||[])overlay($('hotspots'),spot.rect,'hotspot',spot.label||spot.function_id,spot.function_id);
    const list=$('function-list');list.replaceChildren();const functions=(data.functions||[]).filter(f=>!current.function_ids||current.function_ids.includes(f.id));for(const f of functions){const b=make('button',f.id+' · '+(f.title||f.label||f.element||''));b.type='button';b.dataset.functionId=f.id;b.onclick=()=>showFunction(f.id);list.append(b);}if(functions.length)showFunction(functions.find(f=>f.id===selectedFunction)?.id||functions[0].id);else $('function-detail').replaceChildren(make('p','Chưa có function map trong phạm vi này.'));
    showMode(display);$('footer').textContent=`${data.screen_id} · ${current.id} · ${mode==='approved'?meta.baseline_id:'NOT_REVIEWED'} · Design approval, kiểm thử sản phẩm và xác minh phần cứng là các trạng thái riêng.`;
  }
  $('show-image').onclick=()=>showMode('image');$('show-live').onclick=()=>showMode('live');
  window.inspire={getState:()=>({mode,variant:current?.id,display,function:selectedFunction}),selectVariant:id=>{const next=variants.find(v=>v.id===id);if(!next)throw Error('Unknown variant');current=next;render()}};
  render();
})();
