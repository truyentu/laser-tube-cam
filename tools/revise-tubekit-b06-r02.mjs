import fs from 'node:fs';import assert from 'node:assert/strict';
const base='docs/drafts/tubekit/B06/R02',p=base+'/flow.js';let js=fs.readFileSync(p,'utf8');
const replace=(a,b)=>{assert(js.includes(a),'Missing original: '+a);js=js.replace(a,b);};
replace("s.selectedResults.add(2);render();}","s.selectedResults.add(0);render();}");
replace("html='<label class=\"long-label\">File name<input class=\"filename\" id=\"filename\" value=\"tube-job.review.json\"></label>","html='<p class=\"field-note\" id=\"save-next\">'+(s.pending?'Continue with '+(s.pending==='new'?'New project':'Open project')+' after retaining this snapshot.':'Retain a review snapshot in this tab.')+'</p><label class=\"long-label\">File name<input class=\"filename\" id=\"filename\" value=\"tube-job.review.json\"></label>");
const start=js.indexOf("s.exportText=`REVIEW SUMMARY ONLY"),end=js.indexOf(";close();open('receipt');return;}",start);assert(start>0&&end>start);
js=js.slice(0,start)+"s.exportText=`REVIEW SUMMARY ONLY — not a machine-ready LTCP file\\nRequested name: ${name}\\nScope: ${which}\\nResults: ${rows.length}\\n`+rows.map(r=>`Result ${s.results.indexOf(r)+1} · ${r.name}\\n${r.placements.length} placements × ${r.repeats} repeats; Order: ${r.order.join('→')}\\nStock: ${r.length} mm · Spacing: ${r.gap} mm · Reserved tail: ${r.tail} mm\\nUsed span: ${measure(r).used} mm · Remnant: ${measure(r).remaining} mm`).join('\\n\\n')+'\\n\\nToolpaths / layers / normals / units validation: OPEN\\nNo file written; no machine connection.'"+js.slice(end);
replace("if(kind==='open'){$('#open-fixture').onclick=()=>{s.openChoice='fixture';$('#open-preview').textContent='Static 3-part fixture; no nesting results';};if(s.saved)$('#open-saved').onclick=()=>{s.openChoice='saved';$('#open-preview').textContent='Retained snapshot: '+s.saved.data.results.length+' results';};}","if(kind==='open'){const choose=which=>{s.openChoice=which;$('#open-fixture').classList.toggle('active',which==='fixture');$('#open-saved')?.classList.toggle('active',which==='saved');$('#open-preview').textContent=which==='saved'?'Retained snapshot: '+s.saved.data.results.length+' results · demand / stock / order; no disk read':'Static 3-part review fixture; no nesting results';};$('#open-fixture').onclick=()=>choose('fixture');if(s.saved)$('#open-saved').onclick=()=>choose('saved');}");
const d=JSON.parse(fs.readFileSync(base+'/REVIEW_DATA.json','utf8'));
js=js.replace(/ const states=\[[^\n]+;/,' const states='+JSON.stringify(d.variants.map(v=>v.state))+';');
replace("if(v==='files-menu')fileMenu();",`if(v==='save-invalid'){open('save');$('#filename').value='wrong.epf';confirm();}
  if(v==='dirty-save'){s.pending='new';open('save');}
  if(v==='open-retained'){current().order=[4,1,2,3];current().strategy='manual';open('save');confirm();open('open');$('#open-saved').click();}
  if(v==='files-menu')fileMenu();`);
replace("if(v==='export-empty')confirm();if(v==='export-preview')confirm();", "if(v==='export-all')$('#export-scope').value='all';if(v==='export-unchecked'){$('#export-scope').value='selected';confirm();}if(v==='export-stale'){s.parts[0].demand=4;s.stale=true;render();confirm();}if(v==='export-empty')confirm();if(v==='export-preview'){$('#export-scope').value='all';confirm();}");
fs.writeFileSync(p,js);
fs.appendFileSync(base+'/flow.css','\n#flow-dialog[data-kind=receipt]{width:820px}#flow-dialog[data-kind=receipt] .meta-preview{max-height:355px;line-height:1.65}#save-next{margin:0 0 4px}\n');
console.log('B06 mutable revision applied; old snapshots/baselines untouched.');
