import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import assert from 'node:assert/strict';
import {buildReview,prepareSnapshot,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';

const base='docs/drafts/tubekit/B04/R02',old='docs/drafts/tubekit/B04/review/NEST-R01-P1';
const source='docs/ui-reference/tubekit/B04-R02-source',manual='docs/ui-reference/tubekit/B04-B06-manual';
const read=p=>JSON.parse(fs.readFileSync(p,'utf8').replace(/^\uFEFF/,''));
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const put=(p,v)=>{fs.mkdirSync(path.dirname(p),{recursive:true});fs.writeFileSync(p,typeof v==='string'?v:JSON.stringify(v,null,2)+'\n');};
const rel=p=>path.relative(base,p).replaceAll('\\','/');
const copy=(a,b)=>{fs.mkdirSync(path.dirname(b),{recursive:true});if(fs.existsSync(b))assert.equal(sha(a),sha(b),'Existing copy drift: '+b);else fs.copyFileSync(a,b,fs.constants.COPYFILE_EXCL);};
const assets=['prototype.html','prototype.css','ribbon.js','flow.css','flow.js'];
const openItems=[
 'Manual edition/current-build match UNKNOWN. Native quantity 1→3 was observed; general numeric bounds/errors and stock-field editing remain OPEN.',
 'Native Manual stock Confirm, insertion and six-button placement popup were observed. Remove click did not establish a mutation; move/rotation outcomes remain OPEN. Target move/remove fixture behavior is PROPOSED.',
 'One checked Circle example established lock retention and replacement of its unlocked manual result. Outside-checked-scope/multi-profile replacement and general optimizer behavior remain PROPOSED or OPEN.',
 'Source two-part example uses span202 including gap2: remnant5798, utilization3.367%. The target now uses this length-span convention; this does not validate arbitrary CAD/common-line/rotation accounting.',
 'Insufficient-stock, fit errors, demand range0..9999, stale blocking and manual one-repeat availability rule are target proposals. Native manual Tube count>1 and general result repeats remain OPEN.',
 'Geometry is schematic. No Qt/CAM solver, disk persistence, machine connection or hardware acceptance. B05/B06 functions remain separate pending scopes.'
];

if(process.argv.includes('--init')){
 assert(!fs.existsSync(base),'Mutable R02 already exists; edit it directly rather than overwriting');
 fs.mkdirSync(base,{recursive:true});for(const n of assets)copy(old+'/'+n,base+'/'+n);
 let js=fs.readFileSync(base+'/flow.js','utf8');
 assert(js.includes('utilization:100*sum/r.length'));
 js=js.replace('utilization:100*sum/r.length','utilization:100*used/r.length');
 js=js.replace('Remnant includes reserved tail\\nOrder:', 'Remnant includes reserved tail\\nUsed span: ${measure(r).used} mm (includes spacing)\\nOrder:');
 js=js.replace('Replaces unlocked automatic results on Confirm. Locked results are retained.','Replaces all unlocked results on Confirm, including manual stock and results outside the checked scope. Locked results are retained.');
 js=js.replace(/const states=\[[^\n]+?\];/, "const states=['loaded','nest','nest-selected','nest-invalid','nest-insufficient','nested','manual-stock','manual-empty','manual-placed','lock-rebuild','placement-menu'];");
 js=js.replace("if(v==='manual-stock')open('stock');", "if(v==='lock-rebuild'){s.parts=[copy(initial[0])];s.results=[];s.current=-1;s.currentPart=0;s.checked=new Set([0]);const c=cfg();c.scope='checked';nesting(c);s.results[0].locked=true;s.parts[0].demand=3;nesting(c);render();}if(v==='placement-menu'){s.results=[];s.current=-1;open('stock');$('#stock-profile').value='2';confirm();s.checked.add(2);place();placementMenu(0);}if(v==='manual-stock')open('stock');");
 put(base+'/flow.js',js);
 put(base+'/prototype.html',fs.readFileSync(base+'/prototype.html','utf8').replace('B04–B06 · INTERACTIVE REVIEW','B04 R02 · NEST REVIEW'));

 const inventory=read(source+'/LIVE-CAPTURE-INVENTORY.json');
 const images=[];
 for(const item of inventory.images){
  const raw=inventory.source_directory+'/'+item.file;assert.equal(sha(raw),item.sha256);
  for(const ext of ['', '.json','.json.action.json'])if(fs.existsSync(raw+ext))copy(raw+ext,source+'/'+item.file+ext);
  images.push({...item,viewed:true,view_method:'Opened full native PNG with view_image in the recorded B04 source session.'});
 }
 const resumed='debug_output/tubekit-b04-resume-r02/40-resumed-main.png',meta=read(resumed+'.json');
 for(const ext of ['', '.json'])copy(resumed+ext,source+'/40-resumed-main.png'+ext);
 images.push({file:'40-resumed-main.png',sha256:sha(resumed),width:meta.image_size[0],height:meta.image_size[1],captured_at:meta.captured_at,window:meta.window,method:meta.method,viewed:true,view_method:'Opened full native PNG with view_image after resume.'});
 const observations={schema_version:1,date:'2026-11-09',source_exe:'C:/RayToolSoftWare/TubeKit/TubeKit.exe',build:'2.0.0.53437 recorded historically; current About not rechecked',revision_match:'UNKNOWN',manual:{path:'docs/raytools/TubeKit.pdf',sha256:sha('docs/raytools/TubeKit.pdf'),physical_pages:[62,63,64,65],printed_labels:[62,63,64,65],images_viewed:true},images,
  observed:[
   'New source session started empty. Created Circle D100/t2/L100, Z0/Z0 through the actual wizard; no app file saved.',
   'All parts shows Circle section6000/count999/gap2/tail0. Part only with no checked library part shows an empty stock table. Cancel preserves parts/results. Checking Circle then Part only shows its section; Confirm creates one result: count1/part1/stock6000/remnant5900/utilization1.667%.',
   'Create nesting tube Confirm with stock6000/gap2/tail0/tube count1 appends a separate empty stock result, preserving the existing automatic result.',
   'Main-window contained keypad changed requested quantity1→3, committed by clicking outside; un-nested2 and total3 appeared while existing results remained.',
   'Activating the part card then insert adds one part to manual stock; its result becomes part1/remnant5900/utilization1.667%, library un-nested1 of3.',
   'Contour click selects a contour. Rendering mode exposes solid geometry. Clicking the solid body exposes Form_ManualOperateNestPart with six buttons matching PDF65. Remove was sent from a separate popup capture but no placement mutation was established in settled result; do not infer success from filename32.',
   'Locking first result and confirming Part only rebuild retains locked part1 and replaces same-profile unlocked manual result with automatic part2, stock6000/remnant5798/utilization3.367%; used span202 includes gap2. This establishes only this single-profile example.',
   'Resumed fresh image40 confirms the same fixture and results are retained. TubeKit PID8080 measured Medium/not elevated; native screenshot recovery is not claimed.'
  ],manual_facts:[
   'PDF62 distinguishes identical and island common-line and three island toolpath strategies; advanced algorithms deferred.',
   'PDF63-64 defines library scope, stock total/reserved tail, non-common-line spacing and rotation flags. Tail placement is distinct from reserved tail.',
   'PDF64-65 separates empty manual-stock creation from part insertion; nested-part popup exposes move/remove/rotation and applies to auto/manual results. Merge Parts is separate.'
  ],open:openItems,
  capture_notes:[
   'Initial High-integrity source blocked input. User restarted; new Medium process allowed input. No UAC/security/guard change.',
   'Wrong-root placement click was refused; titled popup was then separately captured. Sent click and actual UI transition are recorded separately.',
   'Lost foreground was recovered through native Computer Use activation and a fresh capture; no stale input replay.',
   'All36 source PNGs were actually viewed in the recorded source sessions. Raw sidecars may still contain original diagnostic paths; active review assets are packaged separately.',
   'Native part-group header may lag; use individual part line/result rows as evidence. Source final fixture remains unsaved; no file export or machine command.'
  ]};
 put(source+'/OBSERVATIONS.json',observations);
 put(source+'/SOURCE-STUDY.md',`# B04 Nest R02 — observed source and manual\n\n2026-11-09.36 native PNGs actually opened across source intake and resumed verification;4 manual pages62–65 text/images inspected. Original manual SHA256 ${observations.manual.sha256}; edition/build match UNKNOWN. Earlier High-integrity blocker resolved after user restart.\n\n## OBSERVED in the actual app\n${observations.observed.map(x=>'- '+x).join('\n')}\n\n## MANUAL\n${observations.manual_facts.map(x=>'- '+x).join('\n')}\n\n## PROPOSED target adaptations / OPEN\n${openItems.map(x=>'- '+x).join('\n')}\n\n## Capture/control provenance\n${observations.capture_notes.map(x=>'- '+x).join('\n')}\n\n## Image inventory\n${images.map(x=>'- '+x.file+' · '+x.width+'×'+x.height+' · '+x.sha256).join('\n')}\n`);

 const data=read(old+'/REVIEW_DATA.json');data.title='B04 Nest · R02 source-verified review';
 const f=data.functions;
 f[0].evidence='OBSERVED checkbox scope and quantity1→3; MANUAL PDF63. Native general bounds, invalid restore and target stale blocking remain PROPOSED.';f[0].source='10-auto-part-only.png;12-part-checked.png;14-part-only-checked.png;18-quantity-popup.png;20-quantity-committed.png;PDF63';
 f[1].evidence='OBSERVED Auto6000/999/gap2/tail0; manual stock6000/count1. Target ranges and direct numeric entry PROPOSED.';f[1].source='09-auto-all.png;16-manual-stock.png;PDF63-64';
 f[2].evidence='OBSERVED simple Confirm and locked same-profile rebuild. General replacement outside checked scope, capacity/errors and geometric optimization remain PROPOSED/OPEN.';f[2].source='15-auto-result.png;35-auto-result-locked.png;39-lock-rebuild-result.png';f[2].data_effect='Length-only capacity; repeated fixture patterns; remnant=stock-used span; utilization=used span/stock, including inter-part gaps.';
 f[3].evidence='OBSERVED Confirm appends an empty manual stock and retains prior Auto result. Tube count1 observed; general count/repeats and target Available rule remain PROPOSED/OPEN.';f[3].source='16-manual-stock.png;17-manual-empty.png;PDF64';
 f[4].evidence='OBSERVED native insertion and solid-body six-button menu. Native Remove mutation/move/rotation not established; target move/remove checks PROPOSED.';f[4].source='21-part-active.png;22-manual-inserted.png;29-solid-body-click.png;31-placement-window.png;33-placement-settled.png;PDF64-65';
 f[5].evidence='OBSERVED one locked-result retention/rebuild and metrics span202/remnant5798/util3.367%. Multi-profile/outside-scope policy and arbitrary CAD accounting OPEN.';f[5].source='35-auto-result-locked.png;39-lock-rebuild-result.png;40-resumed-main.png';
 data.open_items=openItems;
 data.data.push({key:'results[].used_span / utilization',origin:'Length-only fixture sum(part lengths)+inter-part gaps; native two-part example202/6000',unit:'mm / percent',ownership:'Display convention follows source example; no general CAD/common-line solver validation'});
 const mapping={loaded:['08-circle-created.png','OBSERVED · fresh Circle fixture','Source is one Circle; target keeps three explicit review fixture types.'],nest:['09-auto-all.png','OBSERVED · All parts form','Source one section; target three-profile table, direct input and deferred strategies are adaptations.'],'nest-selected':['14-part-only-checked.png','OBSERVED · checked library Part only','Native checked scope confirmed on one Circle; target checks D50 in a three-profile fixture.'],'nest-invalid':['09-auto-all.png','CONTEXT ONLY · normal Auto Nest','Target validation/error is proposed; no matching native error observed.'],'nest-insufficient':['09-auto-all.png','CONTEXT ONLY · normal Auto Nest','Insufficient-stock atomic failure is target proposed behavior.'],nested:['15-auto-result.png','OBSERVED · one-part automatic result','Native simple result; target has three schematic fixture results.'],'manual-stock':['16-manual-stock.png','OBSERVED · Create nesting tube','Source Tube count1; target keeps its explicit Available/one-repeat proposal.'],'manual-empty':['17-manual-empty.png','OBSERVED · appended empty manual stock','Source Confirm observed; target standalone empty fixture resets other rows for this state.'],'manual-placed':['22-manual-inserted.png','OBSERVED · manual part insertion','Native insertion observed; target strip and direct Place button are adaptations.']};
 for(const v of data.variants){const [file,label,note]=mapping[v.state];v.source={image:rel(source+'/'+file),page:rel(source+'/'+file),label,note};v.note=note;v.draft={html:'prototype.html?state='+v.state};}
 for(const [state,page,file,label,note,ids,profile] of [
  ['lock-rebuild','Results','39-lock-rebuild-result.png','OBSERVED · locked1 + rebuilt2','One Circle fixture matches native counts/span202/remnant5798/util3.367%; general solver and replacement beyond this example remain unverified.',['TK-N03','TK-N06'],'Circle D100 · source-derived fixture'],
  ['placement-menu','Manual stock','29-solid-body-click.png','OBSERVED · native placement menu','Source has6buttons; target offers earlier/later/remove only, with native outcomes OPEN and rotation deferred.',['TK-N05'],'3-part fixture · schematic adaptation']
 ])data.variants.push({id:state,page,state,language:'en-US',profile,source:{image:rel(source+'/'+file),page:rel(source+'/'+file),label,note},draft:{html:'prototype.html?state='+state},function_ids:ids,note});
 put(base+'/REVIEW_DATA.json',data);
 put(base+'/FUNCTIONS.json',{functions:f});
 put(base+'/SPEC.md',`# TK-NEST-004 — B04 Nest R02\n\nEnglish en-US1366×768. **UI/functions NOT_REVIEWED.**11states: ${data.variants.map(v=>v.state).join(', ')}.6contracts TK-N01…N06. This revises only pending B04; B05/B06 and all approved baselines remain separate.\n\n## Source and scope\nManual PDF62–65 text and full page images inspected;36 actual native images viewed, including fresh resume40. Source is a new one-Circle session; default target retains the earlier explicitly schematic three-profile review fixture. The lock-rebuild state uses one Circle to reproduce the native observed counts. Build historically2.0.0.53437; current About and manual-edition match UNKNOWN. Source details/hashes are in source/OBSERVATIONS.json and SOURCE-STUDY.md.\n\n## Changes from R01\n- Utilization now uses **used span including inter-part spacing / stock length**, following observed2×100+gap2=202, remnant5798, utilization3.367% on6000 stock. Empty utilization0. No trailing gap or reserved tail is counted as used span. General CAD/common-line/rotation accounting is unverified.\n- Confirm help accurately warns that the proposed demo policy replaces **all unlocked results, including manual stock and results outside checked scope**, retaining locked rows. Single-profile source lock retention/manual replacement is observed; the broader policy is PROPOSED.\n- Add lock-rebuild and placement-menu visual states; update scope/quantity/manual stock/insertion evidence. No claim that native Remove succeeded.\n\n## Target rules and adaptations\nPart demand integer0..9999; checked library IDs define checked scope. Positive stock length, availability integer0..9999, finite gap/tail≥0 and tail<stock are PROPOSED validation. Target Auto Nest is length-only capacity arithmetic, not geometric optimization. Full identical fixture patterns share repeats; partial stock gets a separate row. Locked assigned demand is subtracted. Invalid/insufficient inputs commit nothing; Cancel preserves demand/results. Stale blocking after demand edits is a target safeguard, not native parity.\n\nManual stock Confirm appends one empty repeat and preserves prior rows, as observed for native Tube count1. The target retains Available as capacity, not a native Tube count control. Place requires exactly one checked same-profile part, remaining demand, free space and non-stale state. Source activates its part card before insert; target uses explicit checkbox+Place. Target Pn menu swaps neighboring fixture placements or removes; source six-button popup is observed but its move/remove/rotation outcomes remain OPEN. Locked rows are retained by Auto rebuild; manual editing of a locked target row is not blocked. Rotation/common-line/merge/tail strategies remain deferred.\n\nRemnant=stock-used span and includes reserved tail. Counts/repeats and requested demand are distinct. Rendering is schematic, source solid graphics are only reference evidence. Shared Sort/Files navigation does not approve those batches. CAM/Machine separate, explicit user stages, .ltcp primary per ADR-002/003; no Qt/CAM implementation, export bytes or hardware operation.\n\n## OPEN / proposed dependencies\n${openItems.map(x=>'- '+x).join('\n')}\n\n## Verification\nRead VERIFICATION.md, VISUAL-QA.md and CAPTURE-REPORT.json when prepared. Browser fixture checks do not establish OEM solver or machine acceptance. Explicit user approval is required before freezing any baseline.\n`);
 console.log(JSON.stringify({status:'AUTHORING_READY',states:data.variants.length,contracts:f.length,source_images:images.length,base}));
}

if(process.argv.includes('--prepare')){
 const report=read(base+'/CAPTURE-REPORT.json');assert.equal(report.status,'PASS');
 assert(fs.existsSync(base+'/VISUAL-QA.md'),'Actually open all PNGs and record visual QA first');
 const data=read(base+'/REVIEW_DATA.json');
 for(const v of data.variants){const result=report.results.find(r=>r.name==='state-'+v.state);assert(result?.image);v.draft.image=rel(result.image);}
 put(base+'/REVIEW_DATA.json',data);buildReview(process.cwd(),base+'/REVIEW_DATA.json',base+'/REVIEW.html');
 const artifacts=[...assets,'SPEC.md','VERIFICATION.md','VISUAL-QA.md','CAPTURE-REPORT.json'].map(n=>({source:base+'/'+n,path:n}));
 for(const n of fs.readdirSync(source))artifacts.push({source:source+'/'+n,path:'source/'+n});
 for(const page of [62,63,64,65])for(const ext of ['.png','.png.json','.txt']){const n='TK-MANUAL-pdf-'+String(page).padStart(3,'0')+ext;artifacts.push({source:manual+'/'+n,path:'manual/'+n});}
 for(const row of report.results)for(const ext of ['', '.json'])artifacts.push({source:row.image+ext,path:(row.name.startsWith('state-')?'screens/'+row.name.slice(6):'qa/'+row.name)+'.png'+ext});
 const plan={screen_id:'TK-NEST-004',baseline_id:'TK-NEST-004-B04-R02-P1',name:data.title,review_data:base+'/REVIEW_DATA.json',sources:[{id:'TK-MANUAL',path:'raytools/TubeKit.pdf',revision:'UNKNOWN edition/build match'},{id:'TK-LIVE-B04-R02',path:source.replace('docs/','')+'/OBSERVATIONS.json',revision:'Focused Circle/native Nest study'}],artifacts};
 put(base+'/PLAN.json',plan);
 assert.equal(verifyProject(process.cwd()).status,'PASS');
 console.log(JSON.stringify(prepareSnapshot(process.cwd(),plan,'docs/drafts/tubekit/B04/review/NEST-R02-P1')));
}
