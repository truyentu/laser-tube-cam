// One-shot plan/evidence authoring after image inspection. Does not prepare/freeze.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
const d='docs/drafts/tubekit-part-correction/R01',base='docs/approved/TK-VIEW-012/VW-R01-P1';
if(fs.existsSync(d+'/PREPARE.json')||fs.existsSync(d+'/review/PC-R01-P1'))throw Error('Already authored; inspect before changing');
const read=p=>JSON.parse(fs.readFileSync(p,'utf8'));
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const write=(p,x)=>fs.writeFileSync(p,JSON.stringify(x,null,2)+'\n',{flag:'wx'});
const qa=read(d+'/QA-a03.json'),prior=read(d+'/QA-a02.json'),data=read(d+'/REVIEW-DATA.json'),inherit=read(d+'/BASELINE-INHERITANCE.json');
if(qa.status!=='PASS'||qa.checks.length!==155||qa.captures.length!==27||qa.browserErrors.length)throw Error('QA incomplete');
for(const c of qa.captures){
 if(sha(c.file)!==c.sha256||prior.captures.find(p=>p.state===c.state)?.sha256!==c.sha256)throw Error('Opened image differs: '+c.state);
}
for(const a of inherit.unchanged_assets)if(sha(d+'/'+a.path)!==a.sha256||sha(base+'/'+a.path)!==a.baseline_sha256)throw Error('Inherited drift: '+a.path);
if(sha(d+'/viewport.js')!==inherit.fixture_delta.draft_sha256)throw Error('Fixture drift');
for(const v of data.variants)v.draft.image='screens-a03/'+v.state+'.png';
fs.writeFileSync(d+'/REVIEW-DATA.json',JSON.stringify(data,null,2)+'\n');
const assets=['prototype.html','prototype.css','flow.css','layers.css','ribbon.js','viewport.css','viewport.js','view.css','view.js','part-correction.css','part-correction.js'];
write(d+'/EVIDENCE.json',{
 date:'2026-11-15',scope:'PC-R01-P1 design only; NOT_REVIEWED',viewport:[1366,768],dpr:1,
 freshBrowserRun:{report:'QA-a03.json',sha256:sha(d+'/QA-a03.json'),checks:155,states:27,browserErrors:0},
 imageInspection:{opened:'All27 screens-a02 PNGs and workflow-a02.png opened using functions.view_image in this continuation',final:'All27 screens-a03 PNGs are byte-identical to the opened a02 images',captures:qa.captures.map(c=>({state:c.state,path:'screens-a03/'+c.state+'.png',sha256:c.sha256,visual:'INSPECTED_BY_IDENTICAL_BYTES'}))},
 sourceReopened:['reference/approved-workspace.png','native/02-section-menu.png','native/04-radius-dialog.png','manual/TK-PC-MANUAL-pdf-053.png','native/12-text-dialog.png','native/16-merge-dialog.png','native/20-long-dialog.png','native/26-replace-dialog.png','native/30-auto-dialog.png','native/34-manual-dialog.png'],
 inheritedAssets:inherit.unchanged_assets,assets:assets.map(p=>({path:p,sha256:sha(d+'/'+p)})),
 productCodeEdited:false,productBuildRun:false,productCTestRun:false,newDesktopInput:false,
 limits:['HTML local staged intent/diagrams only','Native valid geometry commits/disk invariance/eligible rotation untested','No collision accuracy or hardware acceptance','Qt remains R47; design approval and implementation acceptance separate']
});
const artifacts=[];
const add=p=>artifacts.push({source:d+'/'+p,path:p});
function tree(p){for(const e of fs.readdirSync(d+'/'+p,{withFileTypes:true})){const f=p+'/'+e.name;e.isDirectory()?tree(f):add(f);}}
for(const p of [...assets,'SPEC.md','DESIGN.md','FUNCTIONS.md','BASELINE-INHERITANCE.json','QA-a03.json','EVIDENCE.json','VISUAL-QA.md','workflow-a03.png'])add(p);
tree('source');tree('screens-a03');
const sources=['approved/TK-VIEW-012/VW-R01-P1/BASELINE.json','approved/TK-MAIN-001/B07-R01-P1/BASELINE.json','approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json','approved/QT-CRAFT-VIEWPORT-011/CV-R02-P1/BASELINE.json','raytools/TubeKit.pdf'].map((p,i)=>({id:'PC-source-'+i,path:p,sha256:sha('docs/'+p)}));
write(d+'/PREPARE.json',{screen_id:'TK-PART-CORRECTION-013',baseline_id:'PC-R01-P1',name:'Part correction · Section / Curve / Collision',review_data:d+'/REVIEW-DATA.json',sources,artifacts});
console.log(JSON.stringify({status:'PLAN_READY',states:27,contracts:data.functions.length,checks:qa.checks.length,artifacts:artifacts.length,allFinalImagesEqualOpened:true}));
