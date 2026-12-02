import fs from 'node:fs';import assert from 'node:assert/strict';
const b='docs/drafts/tubekit/B07/R01',p=b+'/flow.js';let js=fs.readFileSync(p,'utf8').replaceAll('\r\n','\n');assert(!js.includes('function partMeta'));
const replace=(a,c)=>{assert(js.includes(a),'Missing anchor: '+a);js=js.replace(a,c);};
replace('function render(){','function renderBase(){');replace('function open(kind){','function openBase(kind){');replace('function confirm(){','function confirmBase(){');
replace('function cancel(){close();s.pending=null;','function cancel(){circleDraft=null;close();s.pending=null;');
replace("if(s.playing)return;s.currentPart=p.id;s.current=-1;", "if(s.playing||s.manual)return;s.currentPart=p.id;s.current=-1;");
replace("function nesting(c){const targets=",`function nesting(c){
 for(const p of s.parts){const locked=s.results.filter(r=>r.locked&&r.placements.includes(p.id));if(locked.reduce((n,r)=>n+r.placements.filter(id=>id===p.id).length*r.repeats,0)>p.demand)return 'Locked placements exceed demand. Unlock the affected results before rebuild.';if(locked.some(r=>(r.revision||0)!==(p.revision||0)))return 'Locked result has stale Craft revision. Unlock it before rebuild.';}
 const targets=`);
replace('r.order=orderFor(r);built.push(r);','resultMeta(r);r.order=orderFor(r);built.push(r);');
replace('lastConfig:s.lastConfig||null});}','lastConfig:s.lastConfig||null,nextResultId:s.nextResultId||1});}');
replace("'Retained snapshot: '+s.saved.data.results.length+' results · demand / stock / order; no disk read'", "'Retained snapshot: '+s.saved.data.results.length+' results · demand / stock / order / Craft; no disk read'");
replace('Includes local demand / stock / order\\nNo disk file', 'Includes demand / stock / order / Craft metadata\\nNo disk file');
replace("Remnant: ${measure(r).remaining} mm`)","Remnant: ${measure(r).remaining} mm\\nCraft revision: ${r.revision} · source p${r.profile} · ${JSON.stringify(r.craftSnapshot)}`)");
replace("[r.placements[i],r.placements[j]]=[r.placements[j],r.placements[i]];", "[r.placements[i],r.placements[j]]=[r.placements[j],r.placements[i]];[r.placementKeys[i],r.placementKeys[j]]=[r.placementKeys[j],r.placementKeys[i]];");
replace('r.placements.splice(i,1);','r.placements.splice(i,1);r.placementKeys.splice(i,1);');
replace('function menu(title,items){',"function menu(title,items){$('#menu-content').classList.remove('review-grid');");
replace("states.map(x=>['state-'+x,x]));for(const v", "states.map(x=>['state-'+x,x]));$('#menu-content').classList.add('review-grid');for(const v");
const states=['workspace','part-context','selected','add-menu','display-menu','view-menu','layer','dirty','notice','chooser','diameter','parameters','diameter-error','parameter-error','circle-created','import-bridge','compensation','crafted','nested','craft-stale','locked-stale','locked-demand','retained','export-preview'];
js=js.replace(/ const states=\[[^\n]+;/,' const states='+JSON.stringify(states)+';');
const start=js.indexOf('  const v=new URLSearchParams'),end=js.indexOf('\n }\n initialize();',start);assert(start>0&&end>start);js=js.slice(0,start)+"  workflowInitial(new URLSearchParams(location.search).get('state')||'workspace');"+js.slice(end);
js=js.replace(' initialize();',fs.readFileSync('tools/tubekit-b07-extension.js','utf8')+'\n initialize();');fs.writeFileSync(p,js);
let h=fs.readFileSync(b+'/prototype.html','utf8');h=h.replace('<button disabled>＋</button>','<button id="tool-add" title="Add part">＋</button>');h=h.replace('<div id="context-actions"></div>','<div id="context-actions"></div><p id="view-state"></p><details><summary>Source identity / Craft</summary><p id="identity-summary"></p></details>');fs.writeFileSync(b+'/prototype.html',h);
fs.appendFileSync(b+'/flow.css','\n#flow-dialog[data-kind=chooser],#flow-dialog[data-kind=diameter],#flow-dialog[data-kind=parameters],#flow-dialog[data-kind=compensation],#flow-dialog[data-kind=import-bridge]{width:620px}.profiles{display:grid;grid-template-columns:repeat(5,1fr);gap:8px}.profiles button{padding:12px 4px;background:#fff;border:1px solid #aaa;color:#12385e}.profiles span{display:block;font-size:40px;color:#e87842}.end-columns{display:grid;grid-template-columns:1fr 1fr;gap:12px}.secondary{justify-self:start;padding:6px 18px;background:white;border:1px solid #aaa;color:#12385e}.review-grid{grid-template-columns:repeat(3,minmax(0,1fr))}#menu-dialog:has(.review-grid){width:700px}.review-grid button{font-size:11px!important;padding:9px!important}#view-state{font-size:10px;color:#777}#identity-summary{font-size:10px;overflow-wrap:anywhere}details{margin-top:8px}.layer-color{cursor:pointer}.layer-color.active{outline:2px solid #567697;outline-offset:2px}\n');
console.log(JSON.stringify({status:'REVISED',states:states.length}));
