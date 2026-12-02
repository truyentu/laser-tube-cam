// One-shot creation of a new mutable revision. Never changes R01/approved/prepared.
import fs from 'node:fs';import path from 'node:path';import crypto from 'node:crypto';
const base='docs/drafts/tubekit/settings-layers-v1/R02',old='docs/drafts/tubekit/settings-layers-v1/R01',b07='docs/approved/TK-MAIN-001/B07-R01-P1';
const read=p=>fs.readFileSync(p,'utf8'),write=(p,s)=>fs.writeFileSync(base+'/'+p,s,{flag:'wx'}),sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
if(fs.existsSync(base+'/prototype.html'))throw Error('R02 already exists');
const files=[];function walk(dir){for(const e of fs.readdirSync(dir,{withFileTypes:true})){const p=dir+'/'+e.name;if(e.isDirectory())walk(p);else files.push({path:p,sha256:sha(p)});}}
walk('docs/approved');walk('docs/drafts/tubekit');walk('docs/ui-reference/tubekit/settings-layers-v1-source');files.push({path:'docs/APPROVALS.md',sha256:sha('docs/APPROVALS.md')});
write('PROTECTED-BEFORE.json',JSON.stringify({created_at:new Date().toISOString(),files:files.filter(f=>!f.path.startsWith(base+'/'))},null,2)+'\n');
for(const p of ['prototype.css','flow.css','ribbon.js'])fs.copyFileSync(b07+'/'+p,base+'/'+p,fs.constants.COPYFILE_EXCL);
for(const p of ['model.js','model.test.cjs','CONTRACT.md'])fs.copyFileSync(old+'/'+p,base+'/'+p,fs.constants.COPYFILE_EXCL);
let html=read(b07+'/prototype.html').replace('Integrated workflow review','Settings / Layers V1 · R02').replace('<script src="flow.js" defer></script>','<link rel="stylesheet" href="layers.css"><script src="model.js" defer></script><script src="app.js" defer></script>');
html=html.replace('B07 R01 · WORKFLOW REVIEW','SETTINGS / LAYERS R02 · NOT REVIEWED').replace('<button id="review-states">Review states ▾</button>','<button id="settings">⚙ Project layers</button>');
html=html.replace('<p id="view-state"></p>','<p id="view-state"><span id="selection-summary"></span><br><span id="active-layer-label"></span></p><p id="assign-reason"></p><div id="bindings"></div><p id="preview-status"></p>');
html=html.replace('<span id="status">Ready · CAM</span>','<span id="status"><span id="message" role="status">Ready · CAM</span></span>').replace('<span id="dirty-label">Unsaved changes</span>','<span id="dirty-label"><span id="document-status"></span></span>');
const oldHtml=read(old+'/prototype.html'),dialogs=oldHtml.slice(oldHtml.indexOf('<div class="overlay"'),oldHtml.indexOf('<aside id="review-tools"'));
html=html.replace('</body>',dialogs+'</body>');write('prototype.html',html);
// Scope all imported dialog selectors so they cannot restyle B07 controls.
const oldCss=read(old+'/prototype.css'),start=oldCss.indexOf('.overlay{'),end=oldCss.indexOf('#review-tools{');
const css=oldCss.slice(start,end).replace(/([^{}]+)\{/g,(all,selectors)=>selectors.split(',').map(s=>'.overlay '+s.trim()).join(',')+'{').replaceAll('.overlay .overlay{','.overlay{');
write('layers.css',css+`\n/* Scoped additions only. B07 shell assets remain byte-identical. */
.overlay{inset:27px 0 23px;font:13px "Segoe UI",Arial,sans-serif;color:#253340}
.overlay button{border:1px solid #adb9c2;background:#fff;color:#253340;border-radius:3px;cursor:pointer;padding:7px 14px}
.overlay button:disabled{opacity:.48;cursor:default}.overlay button:hover:not(:disabled){background:#e5f0f7;border-color:#6495b5}
.overlay button:focus-visible,.overlay input:focus,.overlay select:focus{outline:2px solid #237cb1;outline-offset:1px}
.overlay .primary{background:#246e98;color:white;border-color:#246e98;min-width:90px}
.overlay .close{border:0;background:transparent;font-size:24px;padding:0 5px}
.overlay .dialog-footer button{height:auto;min-height:32px}.overlay .muted{color:#72808a;font-size:11px;line-height:1.5}
.overlay .layer-row{padding:8px 9px}.overlay .layer-row.active{border-color:#699abc;background:#dcecf7}
#bindings{font-size:10px}.binding{display:flex;align-items:center;gap:6px;padding:2px 0}.binding i{width:10px;height:10px;border:1px solid #89959d}.binding .picked{color:#166795;font-weight:600}
#assign-reason,#preview-status{font-size:10px;color:#777;line-height:1.5}.results-pane .stale{color:#a95f19}.results-pane tr.current .stale{color:#ffe0a1}.result-state{font-size:9px}
.sl-hit{cursor:pointer;fill:transparent;stroke-width:1.7}.sl-hit.selected{stroke:#ccee44;stroke-dasharray:2 3}.sl-hit:focus-visible{outline:none;filter:drop-shadow(0 0 2px white)}
.sl-label{font:18px Arial;fill:#fff;pointer-events:none}#menu-dialog{position:fixed;margin:0;z-index:9;max-height:calc(100vh - 140px);overflow:auto}#menu-dialog::backdrop{background:transparent}
#menu-dialog button:disabled{opacity:.5}#menu-content .scope-note{font-size:11px;max-width:340px;line-height:1.6;padding:10px}
`);
let app=read(old+'/app.js');
app=app.replace('function message(t){$(\'#message\').textContent=t;}','let inspection="",fixtureMessage="";const fixtureActions={};\nfunction message(t){$("#message").textContent=t;$("#event-log").innerHTML="<p>"+e(t)+"</p>";}');
app=app.replace("$('#inspect').textContent=",'inspection=');
const renderStart=app.indexOf('function render(){'),renderEnd=app.indexOf('function show(name)');
app=app.slice(0,renderStart)+read('tools/settings-layers-r02-render.txt')+'\n'+app.slice(renderEnd);
app=app.replace("$('#review-tools').hidden=true;",'closeMenu();');
app=app.replace("$('#settings').onclick=$('#panel-settings').onclick=openEditor;$('#assign').onclick=openAssign;","$('#settings').onclick=openEditor;");
app=app.replaceAll("$('#swatches')","$('#layer-colors')").replaceAll("$('#parts')","$('#parts-list')").replaceAll("$('#geometry')","$('#tube-scene')");
const bindingStart=app.indexOf("$('#select-all').onclick"),bindingEnd=app.indexOf("$('#dirty-cancel').onclick");
app=app.slice(0,bindingStart)+read('tools/settings-layers-r02-menus.txt')+'\n'+app.slice(bindingEnd);
const reviewStart=app.indexOf("$('#review-toggle').onclick"),reviewEnd=app.indexOf("$('#reset-fixture').onclick");app=app.slice(0,reviewStart)+app.slice(reviewEnd);
app=app.replace(/\$\('#([a-z-]+)'\)\.onclick=/g,(m,id)=>['reset-fixture','empty-fixture','result-context','clear-selection','late-context','busy-fixture','mixed-import','reader-capability','corrupt-snapshot','no-op-state','numeric-invalids','invalid-names','assign-invalids'].includes(id)?`fixtureActions['${id}']=`:m);
app=app.replaceAll("$('#fixture-message').textContent",'fixtureMessage');
app=app.replace("else $('#review-tools').hidden=true;",'else closeMenu();').replace("&&$('#review-tools').hidden",'');
const beforeVariant=app.indexOf("const variant=new URLSearchParams");
app=app.slice(0,beforeVariant)+`function runFixture(command){if(fixtureActions[command]){fixtureActions[command]();inspect();}return {inspection,fixtureMessage};}
window.addEventListener('message',ev=>{if(ev.source===parent&&parent!==window&&ev.data?.type==='SL_REVIEW_COMMAND'){runFixture(ev.data.command);parent.postMessage({type:'SL_REVIEW_STATE',inspection,fixtureMessage},'*');}});
if(new URLSearchParams(location.search).get('review')==='1')window.SLReview={run:runFixture,inspect:()=>{inspect();return inspection;},fixtureMessage:()=>fixtureMessage};
`+app.slice(beforeVariant);
write('app.js',app);
write('SOURCE-NOTES.md',read(old+'/SOURCE-NOTES.md').replace('SL-R01','SL-R02')+'\nR02 repair: reopened B07 part-context/layer, manual56 and native09. Shell authority is selected B07, not R01. Additional inspections and fidelity findings are in FINAL-QA/FIDELITY. No new TubeKit input.\n');
write('review-tools.html',`<!doctype html><html lang="en"><meta charset="utf-8"><title>R02 review fixture wrapper</title><style>body{margin:0;font:13px Segoe UI;background:#152530;color:#eef4fa}header{padding:12px;display:flex;gap:9px;align-items:center}button,select{padding:5px}iframe{width:1366px;height:768px;border:0;background:white}aside{padding:12px}pre{white-space:pre-wrap}.actions{display:flex;gap:7px;flex-wrap:wrap}</style><header><b>R02 · review tools outside target UI</b><select id="state"></select><a href="prototype.html" style="color:#aaddff">Open target alone</a></header><iframe id="target" title="1366×768 target UI" src="prototype.html"></iframe><aside><div id="actions" class="actions"></div><p id="fixture-message"></p><pre id="inspect"></pre></aside><script>const states=${JSON.stringify(['workspace','empty','editor','metadata','invalid','assign','all','mixed','no-selection','suggestions','intent','engrave','result','stale','import','import-blocked','dirty'])};const state=document.querySelector('#state');states.forEach(s=>state.add(new Option(s,s)));state.onchange=()=>document.querySelector('iframe').src='prototype.html?state='+state.value;const commands=${JSON.stringify(['reset-fixture','empty-fixture','result-context','clear-selection','late-context','busy-fixture','mixed-import','reader-capability','corrupt-snapshot','no-op-state','numeric-invalids','invalid-names','assign-invalids'])};commands.forEach(command=>{const b=document.createElement('button');b.textContent=command;b.onclick=()=>document.querySelector('iframe').contentWindow.postMessage({type:'SL_REVIEW_COMMAND',command},'*');document.querySelector('#actions').append(b)});window.addEventListener('message',ev=>{if(ev.source===document.querySelector('iframe').contentWindow&&ev.data?.type==='SL_REVIEW_STATE'){document.querySelector('#inspect').textContent=ev.data.inspection;document.querySelector('#fixture-message').textContent=ev.data.fixtureMessage}});</script></html>`);
console.log(JSON.stringify({created:base,protected_files:files.length,unchanged_shell_assets:['prototype.css','flow.css','ribbon.js'].map(p=>({path:p,sha256:sha(base+'/'+p)}))}));
